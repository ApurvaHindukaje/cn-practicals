#define _WINSOCK_DEPRECATED_NO_WARNINGS
#include <winsock2.h>
#include <windows.h>
#include <iostream>
#include <string>
#include <cstdint>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

volatile bool running = true;

DWORD WINAPI receiveMessages(LPVOID lpParam) {
    SOCKET sock = (SOCKET)(uintptr_t)lpParam;
    char buffer[1024];

    while (running) {
        sockaddr_in fromAddr;
        int fromLen = sizeof(fromAddr);
        int bytes = recvfrom(sock, buffer, sizeof(buffer) - 1, 0,
                             (sockaddr*)&fromAddr, &fromLen);
        if (bytes <= 0) {
            if (!running) break;
            continue;
        }
        buffer[bytes] = '\0';
        cout << "\r" << buffer << "\n> " << flush;
    }
    return 0;
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);

    string ip, name;
    cout << "Enter server IP (e.g., 127.0.0.1): ";
    cin >> ip;
    cout << "Enter your username: ";
    cin >> name;
    cin.ignore(1000, '\n');

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);
    serverAddr.sin_addr.s_addr = inet_addr(ip.c_str());

    // Bind local ephemeral port so recvfrom works before first send if needed
    sockaddr_in localAddr;
    localAddr.sin_family = AF_INET;
    localAddr.sin_port = htons(0);
    localAddr.sin_addr.s_addr = INADDR_ANY;
    bind(sock, (sockaddr*)&localAddr, sizeof(localAddr));

    HANDLE hRecv = CreateThread(NULL, 0, receiveMessages, (LPVOID)(uintptr_t)sock, 0, NULL);

    string joinMsg = "*** " + name + " joined the UDP chat ***";
    sendto(sock, joinMsg.c_str(), (int)joinMsg.length(), 0,
           (sockaddr*)&serverAddr, sizeof(serverAddr));

    cout << "Connected to UDP Chat! Type messages (type '/exit' to quit)." << endl;

    string line;
    while (running) {
        cout << "> " << flush;
        if (!getline(cin, line)) break;
        if (line == "/exit") {
            string leaveMsg = "*** " + name + " left the UDP chat ***";
            sendto(sock, leaveMsg.c_str(), (int)leaveMsg.length(), 0,
                   (sockaddr*)&serverAddr, sizeof(serverAddr));
            running = false;
            break;
        }
        if (line.empty()) continue;

        string fullMsg = "[" + name + "]: " + line;
        sendto(sock, fullMsg.c_str(), (int)fullMsg.length(), 0,
               (sockaddr*)&serverAddr, sizeof(serverAddr));
    }

    closesocket(sock);
    if (hRecv) {
        WaitForSingleObject(hRecv, 1000);
        CloseHandle(hRecv);
    }
    WSACleanup();
    return 0;
}
