#include <winsock2.h>
#include <windows.h>
#include <iostream>
#include <vector>
#include <algorithm>
#include <cstdint>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

vector<SOCKET> clients;
CRITICAL_SECTION cs;

void broadcastMessage(const char* msg, int len, SOCKET senderSock) {
    EnterCriticalSection(&cs);
    for (size_t i = 0; i < clients.size(); i++) {
        if (clients[i] != senderSock) {
            send(clients[i], msg, len, 0);
        }
    }
    LeaveCriticalSection(&cs);
}

DWORD WINAPI handleClient(LPVOID lpParam) {
    SOCKET clientSock = (SOCKET)(uintptr_t)lpParam;
    char buffer[1024];

    while (true) {
        int bytes = recv(clientSock, buffer, sizeof(buffer) - 1, 0);
        if (bytes <= 0) {
            break;
        }
        buffer[bytes] = '\0';
        cout << buffer << endl;
        broadcastMessage(buffer, bytes, clientSock);
    }

    EnterCriticalSection(&cs);
    clients.erase(remove(clients.begin(), clients.end(), clientSock), clients.end());
    int count = (int)clients.size();
    LeaveCriticalSection(&cs);

    cout << "A client disconnected. Active clients: " << count << endl;
    closesocket(clientSock);
    return 0;
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
    InitializeCriticalSection(&cs);

    SOCKET server = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(8080);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(server, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        cout << "Bind failed!" << endl;
        closesocket(server);
        DeleteCriticalSection(&cs);
        WSACleanup();
        return 1;
    }

    listen(server, SOMAXCONN);
    cout << "TCP Multithreaded Chat Server running on port 8080..." << endl;

    while (true) {
        SOCKET clientSock = accept(server, NULL, NULL);
        if (clientSock == INVALID_SOCKET) continue;

        EnterCriticalSection(&cs);
        clients.push_back(clientSock);
        int count = (int)clients.size();
        LeaveCriticalSection(&cs);

        cout << "New client connected! Active clients: " << count << endl;

        HANDLE hThread = CreateThread(NULL, 0, handleClient, (LPVOID)(uintptr_t)clientSock, 0, NULL);
        if (hThread) CloseHandle(hThread);
    }

    closesocket(server);
    DeleteCriticalSection(&cs);
    WSACleanup();
    return 0;
}
