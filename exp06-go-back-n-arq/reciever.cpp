
#include <iostream>
#include <winsock2.h>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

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

void sendInt(SOCKET s, int num) {
    num = htonl(num);
    send(s, (char*)&num, sizeof(num), 0);
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2,2), &wsa);

    SOCKET s = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in server;
    server.sin_family = AF_INET;
    server.sin_port = htons(8080);
    server.sin_addr.s_addr = INADDR_ANY;

    if (bind(s, (sockaddr*)&server, sizeof(server)) == SOCKET_ERROR) {
        cout << "Bind failed!" << endl;
        closesocket(s);
        WSACleanup();
        return 1;
    }
    listen(s, 1);

    cout << "Waiting for sender..." << endl;

    SOCKET client = accept(s, NULL, NULL);

    int expected = 0;
    int lostFrame;
    bool dropped = false;

    cout << "Enter frame number to simulate loss (-1 for none): ";
    cin >> lostFrame;

    while(true) {

        int frame = recvInt(client);

        if(frame == -1)
            break;

        cout << "\nReceived Frame: " << frame << endl;

        if(frame == lostFrame && !dropped) {

            cout << "Frame " << frame << " Lost!" << endl;
            dropped = true;

        }
        else if(frame == expected) {

            cout << "Frame " << frame << " Accepted" << endl;
            expected++;

        }
        else {

            cout << "Out of order! Frame rejected" << endl;

        }

        cout << "Sending ACK: " << expected << endl;
        sendInt(client, expected);
    }

    closesocket(client);
    closesocket(s);
    WSACleanup();

    return 0;
}
