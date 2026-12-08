#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <iostream>
#include <fstream>
#include <string>
#include <algorithm>
#include <winsock2.h>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

bool recvAll(SOCKET s, char* data, int size) {
    int total = 0;
    while (total < size) {
        int n = recv(s, data + total, size - total, 0);
        if (n <= 0) return false;
        total += n;
    }
    return true;
}

bool sendAll(SOCKET s, const char* data, int size) {
    int total = 0;
    while (total < size) {
        int n = send(s, data + total, size - total, 0);
        if (n <= 0) return false;
        total += n;
    }
    return true;
}

string getBaseName(const string& path) {
    size_t pos = path.find_last_of("/\\");
    if (pos == string::npos) return path;
    return path.substr(pos + 1);
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET server = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(8080);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(server, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        cout << "Bind failed!" << endl;
        closesocket(server);
        WSACleanup();
        return 1;
    }

    listen(server, 1);
    cout << "TCP Audio/Video Server waiting on port 8080..." << endl;

    SOCKET client = accept(server, NULL, NULL);
    if (client == INVALID_SOCKET) {
        cout << "Accept failed!" << endl;
        closesocket(server);
        WSACleanup();
        return 1;
    }
    cout << "Client connected!" << endl;

    while (true) {
        int netChoice = 0;
        if (!recvAll(client, (char*)&netChoice, sizeof(netChoice)))
            break;
        int choice = ntohl(netChoice);

        if (choice == 3) {
            cout << "Client exited." << endl;
            break;
        }

        if (choice != 1 && choice != 2) {
            cout << "Unknown option received." << endl;
            continue;
        }

        int netNameLen = 0;
        if (!recvAll(client, (char*)&netNameLen, sizeof(netNameLen)))
            break;
        int nameLen = ntohl(netNameLen);
        if (nameLen <= 0 || nameLen > 512) break;

        string filename(nameLen, '\0');
        if (!recvAll(client, &filename[0], nameLen))
            break;

        long long fileSize = 0;
        if (!recvAll(client, (char*)&fileSize, sizeof(fileSize)))
            break;

        string outName = "received_" + getBaseName(filename);
        ofstream outFile(outName.c_str(), ios::binary);
        if (!outFile) {
            cout << "Cannot create output file: " << outName << endl;
            break;
        }

        cout << "\nReceiving " << (choice == 1 ? "Audio" : "Video")
             << " file: " << outName << " (" << fileSize << " bytes)..." << endl;

        char buffer[4096];
        long long remaining = fileSize;
        while (remaining > 0) {
            int chunk = (int)min((long long)sizeof(buffer), remaining);
            if (!recvAll(client, buffer, chunk))
                break;
            outFile.write(buffer, chunk);
            remaining -= chunk;
        }
        outFile.close();

        if (remaining == 0) {
            cout << "Saved successfully as: " << outName << endl;
            char ack[4] = "ACK";
            sendAll(client, ack, 3);
        } else {
            cout << "Transfer interrupted! Remaining bytes: " << remaining << endl;
            break;
        }
    }

    closesocket(client);
    closesocket(server);
    WSACleanup();
    return 0;
}
