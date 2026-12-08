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

bool waitReadable(SOCKET sock, int timeoutMs) {
    fd_set readfds;
    FD_ZERO(&readfds);
    FD_SET(sock, &readfds);
    timeval tv;
    tv.tv_sec = timeoutMs / 1000;
    tv.tv_usec = (timeoutMs % 1000) * 1000;
    return select(0, &readfds, NULL, NULL, &tv) > 0;
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);

    string ip;
    cout << "Enter server IP (e.g., 127.0.0.1): ";
    cin >> ip;

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);
    serverAddr.sin_addr.s_addr = inet_addr(ip.c_str());

    while (true) {
        int choice;
        cout << "\n===== UDP FILE TRANSFER MENU =====" << endl;
        cout << "1. Send Script File (.bat / .py / .ps1)" << endl;
        cout << "2. Send Text File (.txt)" << endl;
        cout << "3. Send Audio File (.wav / .mp3)" << endl;
        cout << "4. Send Video File (.mp4 / .avi)" << endl;
        cout << "5. Exit" << endl;
        cout << "Enter choice: ";
        cin >> choice;

        if (choice == 5) {
            const char* exitMsg = "EXIT";
            sendto(sock, exitMsg, 4, 0, (sockaddr*)&serverAddr, sizeof(serverAddr));
            cout << "Exiting..." << endl;
            break;
        }

        if (choice < 1 || choice > 4) {
            cout << "Invalid choice!" << endl;
            continue;
        }

        string filePath;
        cout << "Enter file path/name: ";
        cin >> filePath;

        ifstream inFile(filePath.c_str(), ios::binary | ios::ate);
        if (!inFile) {
            cout << "File not found: " << filePath << endl;
            continue;
        }

        long long fileSize = (long long)inFile.tellg();
        inFile.seekg(0, ios::beg);

        string header = "START|" + getBaseName(filePath) + "|" + to_string(fileSize);

        bool ready = false;
        for (int attempt = 0; attempt < 5; attempt++) {
            sendto(sock, header.c_str(), (int)header.length(), 0,
                   (sockaddr*)&serverAddr, sizeof(serverAddr));

            if (waitReadable(sock, 1000)) {
                char resp[32] = {0};
                sockaddr_in fromAddr;
                int fromLen = sizeof(fromAddr);
                int r = recvfrom(sock, resp, sizeof(resp) - 1, 0,
                                 (sockaddr*)&fromAddr, &fromLen);
                if (r > 0 && string(resp, r) == "READY") {
                    ready = true;
                    break;
                }
            }
            cout << "Waiting for server READY... retry " << (attempt + 1) << endl;
        }

        if (!ready) {
            cout << "Server did not respond!" << endl;
            inFile.close();
            continue;
        }

        cout << "Sending " << getBaseName(filePath) << " (" << fileSize << " bytes)..." << endl;

        int seq = 0;
        bool failed = false;

        while (inFile.good() && !failed) {
            UdpPacket pkt;
            inFile.read(pkt.data, CHUNK_SIZE);
            int bytesRead = (int)inFile.gcount();
            if (bytesRead <= 0) break;

            pkt.seq = htonl(seq);
            pkt.len = htonl(bytesRead);
            int pktSize = (int)(sizeof(int) * 2 + bytesRead);

            bool acked = false;
            for (int retry = 0; retry < 10; retry++) {
                sendto(sock, (char*)&pkt, pktSize, 0,
                       (sockaddr*)&serverAddr, sizeof(serverAddr));

                if (waitReadable(sock, 500)) {
                    int netAck = -1;
                    sockaddr_in fromAddr;
                    int fromLen = sizeof(fromAddr);
                    int r = recvfrom(sock, (char*)&netAck, sizeof(netAck), 0,
                                     (sockaddr*)&fromAddr, &fromLen);
                    if (r == sizeof(netAck) && ntohl(netAck) == seq) {
                        acked = true;
                        break;
                    }
                }
            }

            if (!acked) {
                cout << "Timeout at packet " << seq << ". Transfer failed!" << endl;
                failed = true;
            }
            seq++;
        }

        inFile.close();
        if (!failed) {
            cout << "File sent successfully in " << seq << " UDP packets!" << endl;
        }
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}
