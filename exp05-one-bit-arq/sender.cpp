
#define _WINSOCK_DEPRECATED_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#include <iostream>
#include <string>
#include <cstring>
#include <winsock2.h>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2,2), &wsa);

    SOCKET s = socket(AF_INET, SOCK_STREAM, 0);

    string ip;
    cout << "Enter receiver IP (e.g., 127.0.0.1): ";
    cin >> ip;

    sockaddr_in server;
    server.sin_family = AF_INET;
    server.sin_port = htons(8080);
    server.sin_addr.s_addr = inet_addr(ip.c_str());

    if (connect(s, (sockaddr*)&server, sizeof(server)) == SOCKET_ERROR) {
        cout << "Connection failed!" << endl;
        closesocket(s);
        WSACleanup();
        return 1;
    }

    int n;
    cout << "Enter number of frames: ";
    cin >> n;

    char frame[20], ack[20];

    int bit = 0;

    for(int i = 1; i <= n; i++) {

        memset(frame, 0, sizeof(frame));
        memset(ack, 0, sizeof(ack));
        sprintf(frame, "Frame %d Bit %d", i, bit);

        cout << "\nSending: " << frame << endl;
        send(s, frame, sizeof(frame), 0);

        int r = recv(s, ack, sizeof(ack), 0);
        if(r <= 0) {
            cout << "Receiver disconnected!" << endl;
            break;
        }

        cout << "Received ACK: " << ack << endl;

        bit = 1 - bit;
    }

    closesocket(s);
    WSACleanup();

    return 0;
}
