
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define _WINSOCK_DEPRECATED_NO_WARNINGS
#include <iostream>
#include <string>
#include <algorithm>
#include <winsock2.h>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

void sendInt(SOCKET s, int num) {
    num = htonl(num);
    send(s, (char*)&num, sizeof(num), 0);
}

int recvInt(SOCKET s) {
    int num = 0;
    char* p = (char*)&num;
    int total = 0;
    while (total < (int)sizeof(num)) {
        int bytes = recv(s, p + total, (int)sizeof(num) - total, 0);
        if (bytes <= 0)
            return -1;
        total += bytes;
    }
    return ntohl(num);
}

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

    if(connect(s, (sockaddr*)&server, sizeof(server)) == SOCKET_ERROR) {
        cout << "Connection failed!" << endl;
        closesocket(s);
        WSACleanup();
        return 1;
    }

    int n, windowSize;

    cout << "Enter number of frames: ";
    cin >> n;

    cout << "Enter window size: ";
    cin >> windowSize;

    int base = 0;

    while(base < n) {

        cout << "\nSending window:\n";

        int count = min(windowSize, n - base);

        // Send all frames in the window
        for(int i = base; i < base + count; i++) {
            cout << "Sending Frame " << i << endl;
            sendInt(s, i);
        }

        // Receive ACKs
        int ack = base;

        for(int i = 0; i < count; i++) {
            ack = recvInt(s);
            if(ack == -1) {
                cout << "Connection lost!" << endl;
                closesocket(s);
                WSACleanup();
                return 1;
            }
            cout << "Received ACK: " << ack << endl;
        }

        // Update base using cumulative ACK
        if(ack > base) {
            base = ack;
        }

        if(base < n) {
            cout << "Retransmitting from Frame " << base << endl;
        }
    }

    // End communication
    sendInt(s, -1);

    cout << "\nAll frames sent successfully!" << endl;

    closesocket(s);
    WSACleanup();

    return 0;
}
