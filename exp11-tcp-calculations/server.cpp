#include <iostream>
#include <winsock2.h>
#include <cmath>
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

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2,2), &wsa);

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

    cout << "Waiting for client..." << endl;

    SOCKET client = accept(server, NULL, NULL);
    if (client == INVALID_SOCKET) {
        cout << "Accept failed!" << endl;
        closesocket(server);
        WSACleanup();
        return 1;
    }

    int choice = 0;
    double a = 0, b = 0, result = 0;

    while(true) {

        if (!recvAll(client, (char*)&choice, sizeof(choice)))
            break;
        choice = ntohl(choice);

        if(choice == 3)
            break;

        if(choice == 1) {

            if (!recvAll(client, (char*)&a, sizeof(a))) break;
            if (!recvAll(client, (char*)&b, sizeof(b))) break;

            int op = 0;
            if (!recvAll(client, (char*)&op, sizeof(op))) break;
            op = ntohl(op);

            if(op == 1)
                result = a + b;
            else if(op == 2)
                result = a - b;
            else if(op == 3)
                result = a * b;
            else if(op == 4 && b != 0)
                result = a / b;
            else
                result = 0;

            cout << "Arithmetic result: " << result << endl;
            send(client, (char*)&result, sizeof(result), 0);
        }

        else if(choice == 2) {

            if (!recvAll(client, (char*)&a, sizeof(a))) break;

            int op = 0;
            if (!recvAll(client, (char*)&op, sizeof(op))) break;
            op = ntohl(op);

            double rad = a * 3.14159265 / 180.0;

            if(op == 1)
                result = sin(rad);
            else if(op == 2)
                result = cos(rad);
            else
                result = tan(rad);

            cout << "Trigonometric result: " << result << endl;
            send(client, (char*)&result, sizeof(result), 0);
        }
    }

    cout << "Client disconnected." << endl;

    closesocket(client);
    closesocket(server);
    WSACleanup();

    return 0;
}
