#define _WINSOCK_DEPRECATED_NO_WARNINGS
#include <iostream>
#include <fstream>
#include <string>
#include <cstring>
#include <winsock2.h>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

#define CHUNK_SIZE 1024

struct UdpPacket {
    int seq;
    int len;
    char data[CHUNK_SIZE];
};

string getBaseName(const string& path) {
    size_t pos = path.find_last_of("/\\");
    if (pos == string::npos) return path;
    return path.substr(pos + 1);
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in serverAddr, clientAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(sock, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Bind failed!" << endl;
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    cout << "UDP File Transfer Server listening on port 8080..." << endl;

    char ctrlBuf[1024];
    int clientLen = sizeof(clientAddr);

    while (true) {
        memset(ctrlBuf, 0, sizeof(ctrlBuf));
        int bytes = recvfrom(sock, ctrlBuf, sizeof(ctrlBuf) - 1, 0,
                             (sockaddr*)&clientAddr, &clientLen);
        if (bytes <= 0) continue;

        string msg(ctrlBuf, bytes);
        if (msg == "EXIT") {
            cout << "Client requested exit." << endl;
            break;
        }

        if (msg.rfind("START|", 0) != 0) continue;

        size_t p1 = msg.find('|', 6);
        if (p1 == string::npos) continue;

        string filename = msg.substr(6, p1 - 6);
        long long fileSize = stoll(msg.substr(p1 + 1));
        string outName = "received_" + getBaseName(filename);

        ofstream outFile(outName.c_str(), ios::binary);
        if (!outFile) {
            cout << "Failed to open output file: " << outName << endl;
            continue;
        }

        const char* ready = "READY";
        sendto(sock, ready, 5, 0, (sockaddr*)&clientAddr, clientLen);

        cout << "\nReceiving file: " << outName << " (" << fileSize << " bytes)..." << endl;

        int expectedSeq = 0;
        long long totalReceived = 0;

        while (totalReceived < fileSize) {
            UdpPacket pkt;
            int r = recvfrom(sock, (char*)&pkt, sizeof(pkt), 0,
                             (sockaddr*)&clientAddr, &clientLen);
            if (r < (int)(sizeof(int) * 2)) continue;

            int seq = ntohl(pkt.seq);
            int len = ntohl(pkt.len);

            if (seq == expectedSeq && len > 0 && len <= CHUNK_SIZE) {
                outFile.write(pkt.data, len);
                totalReceived += len;
                expectedSeq++;
            }

            int netAck = htonl(seq);
            sendto(sock, (char*)&netAck, sizeof(netAck), 0,
                   (sockaddr*)&clientAddr, clientLen);
        }

        outFile.close();
        cout << "File received successfully: " << outName
             << " (" << totalReceived << " bytes)" << endl;
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}
