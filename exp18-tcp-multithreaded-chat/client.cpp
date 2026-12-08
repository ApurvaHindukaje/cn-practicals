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
        int bytes = recv(sock, buffer, sizeof(buffer) - 1, 0);
        if (bytes <= 0) {
            if (running) cout << "\nDisconnected from server." << endl;
            running = false;
            break;
        }
        buffer[bytes] = '\0';
        cout << "\r" << buffer << "\n> " << flush;
    }
    return 0;
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET sock = socket(AF_INET, SOCK_STREAM, 0);

    string ip, name;
    cout << "Enter server IP (e.g., 127.0.0.1): ";
    cin >> ip;
    cout << "Enter your username: ";
    cin >> name;
    cin.ignore(1000, '\n');

    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(8080);
    addr.sin_addr.s_addr = inet_addr(ip.c_str());

    if (connect(sock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        cout << "Connection failed!" << endl;
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    cout << "Connected to TCP Chat! Type messages (type '/exit' to quit)." << endl;

    HANDLE hRecv = CreateThread(NULL, 0, receiveMessages, (LPVOID)(uintptr_t)sock, 0, NULL);

    string joinMsg = "*** " + name + " joined the chat ***";
    send(sock, joinMsg.c_str(), (int)joinMsg.length(), 0);

    string line;
    while (running) {
        cout << "> " << flush;
        if (!getline(cin, line)) break;
        if (line == "/exit") {
            string leaveMsg = "*** " + name + " left the chat ***";
            send(sock, leaveMsg.c_str(), (int)leaveMsg.length(), 0);
            running = false;
            break;
        }
        if (line.empty()) continue;

        string fullMsg = "[" + name + "]: " + line;
        if (send(sock, fullMsg.c_str(), (int)fullMsg.length(), 0) == SOCKET_ERROR) {
            cout << "Send failed!" << endl;
            running = false;
            break;
        }
    }

    shutdown(sock, SD_BOTH);
    closesocket(sock);
    if (hRecv) {
        WaitForSingleObject(hRecv, 1000);
        CloseHandle(hRecv);
    }
    WSACleanup();
    return 0;
}
