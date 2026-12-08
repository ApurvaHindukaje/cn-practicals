#define _WINSOCK_DEPRECATED_NO_WARNINGS
#include <iostream>
#include <fstream>
#include <string>
#include <winsock2.h>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

bool sendAll(SOCKET s, const char* data, int size) {
    int total = 0;
    while (total < size) {
        int n = send(s, data + total, size - total, 0);
        if (n <= 0) return false;
        total += n;
    }
    return true;
}

bool recvAll(SOCKET s, char* data, int size) {
    int total = 0;
    while (total < size) {
        int n = recv(s, data + total, size - total, 0);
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

    SOCKET client = socket(AF_INET, SOCK_STREAM, 0);

    string ip;
    cout << "Enter server IP (e.g., 127.0.0.1): ";
    cin >> ip;

    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(8080);
    addr.sin_addr.s_addr = inet_addr(ip.c_str());

    if (connect(client, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        cout << "Connection failed!" << endl;
        closesocket(client);
        WSACleanup();
        return 1;
    }
    cout << "Connected to server!" << endl;

    while (true) {
        int choice;
        cout << "\n===== TCP AUDIO / VIDEO TRANSFER =====" << endl;
        cout << "1. Audio File Transfer (.mp3 / .wav)" << endl;
        cout << "2. Video File Transfer (.mp4 / .avi)" << endl;
        cout << "3. Exit" << endl;
        cout << "Enter choice: ";
        cin >> choice;

        if (choice == 3) {
            int netChoice = htonl(choice);
            sendAll(client, (char*)&netChoice, sizeof(netChoice));
            cout << "Exiting..." << endl;
            break;
        }

        if (choice != 1 && choice != 2) {
            cout << "Invalid choice!" << endl;
            continue;
        }

        string filePath;
        cout << "Enter " << (choice == 1 ? "audio" : "video") << " file path/name: ";
        cin >> filePath;

        ifstream inFile(filePath.c_str(), ios::binary | ios::ate);
        if (!inFile) {
            cout << "File not found: " << filePath << endl;
            continue;
        }

        long long fileSize = (long long)inFile.tellg();
        inFile.seekg(0, ios::beg);

        string baseName = getBaseName(filePath);
        int netChoice = htonl(choice);
        int netNameLen = htonl((int)baseName.length());

        if (!sendAll(client, (char*)&netChoice, sizeof(netChoice)) ||
            !sendAll(client, (char*)&netNameLen, sizeof(netNameLen)) ||
            !sendAll(client, baseName.c_str(), (int)baseName.length()) ||
            !sendAll(client, (char*)&fileSize, sizeof(fileSize))) {
            cout << "Failed to send header!" << endl;
            break;
        }

        cout << "Sending " << baseName << " (" << fileSize << " bytes)..." << endl;

        char buffer[4096];
        while (inFile.read(buffer, sizeof(buffer)) || inFile.gcount() > 0) {
            if (!sendAll(client, buffer, (int)inFile.gcount())) {
                cout << "Transfer failed!" << endl;
                inFile.close();
                closesocket(client);
                WSACleanup();
                return 1;
            }
        }
        inFile.close();

        char ack[4] = {0};
        if (recvAll(client, ack, 3)) {
            cout << "Server confirmed (" << ack << "): File transferred successfully!" << endl;
        } else {
            cout << "Did not receive server confirmation." << endl;
            break;
        }
    }

    closesocket(client);
    WSACleanup();
    return 0;
}
