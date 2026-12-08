#define _WINSOCK_DEPRECATED_NO_WARNINGS
#include <winsock2.h>
#include <windows.h>
#include <iostream>
#include <vector>
#include <string>
#include <cstdint>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

vector<sockaddr_in> clients;
CRITICAL_SECTION cs;
volatile bool running = true;

bool sameClient(const sockaddr_in& a, const sockaddr_in& b) {
    return a.sin_addr.s_addr == b.sin_addr.s_addr && a.sin_port == b.sin_port;
}

void registerClient(const sockaddr_in& addr) {
    EnterCriticalSection(&cs);
    bool found = false;
    for (size_t i = 0; i < clients.size(); i++) {
        if (sameClient(clients[i], addr)) {
            found = true;
            break;
        }
    }
    if (!found) {
        clients.push_back(addr);
        cout << "Registered client " << inet_ntoa(addr.sin_addr)
             << ":" << ntohs(addr.sin_port)
             << " (Total: " << clients.size() << ")" << endl;
    }
    LeaveCriticalSection(&cs);
}

void broadcastMessage(SOCKET sock, const char* msg, int len, const sockaddr_in* exclude) {
    EnterCriticalSection(&cs);
    for (size_t i = 0; i < clients.size(); i++) {
        if (exclude != NULL && sameClient(clients[i], *exclude))
            continue;
        sendto(sock, msg, len, 0, (sockaddr*)&clients[i], sizeof(clients[i]));
    }
    LeaveCriticalSection(&cs);
}

DWORD WINAPI receiverThread(LPVOID lpParam) {
    SOCKET sock = (SOCKET)(uintptr_t)lpParam;
    char buffer[1024];

    while (running) {
        sockaddr_in senderAddr;
        int senderLen = sizeof(senderAddr);
        int bytes = recvfrom(sock, buffer, sizeof(buffer) - 1, 0,
                             (sockaddr*)&senderAddr, &senderLen);
        if (bytes <= 0) continue;

        buffer[bytes] = '\0';
        registerClient(senderAddr);
        cout << buffer << endl;
        broadcastMessage(sock, buffer, bytes, &senderAddr);
    }
    return 0;
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
    InitializeCriticalSection(&cs);

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(8080);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(sock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        cout << "Bind failed!" << endl;
        closesocket(sock);
        DeleteCriticalSection(&cs);
        WSACleanup();
        return 1;
    }

    cout << "UDP Multithreaded Chat Server listening on port 8080..." << endl;
    cout << "Type messages to broadcast from server, or '/exit' to stop." << endl;

    HANDLE hRecv = CreateThread(NULL, 0, receiverThread, (LPVOID)(uintptr_t)sock, 0, NULL);

    string line;
    while (running) {
        if (!getline(cin, line)) break;
        if (line == "/exit") {
            running = false;
            break;
        }
        if (line.empty()) continue;

        string msg = "[Server]: " + line;
        broadcastMessage(sock, msg.c_str(), (int)msg.length(), NULL);
    }

    closesocket(sock);
    if (hRecv) {
        WaitForSingleObject(hRecv, 1000);
        CloseHandle(hRecv);
    }
    DeleteCriticalSection(&cs);
    WSACleanup();
    return 0;
}
