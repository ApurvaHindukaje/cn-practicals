
#define _WINSOCK_DEPRECATED_NO_WARNINGS
#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

string divide(string data, string key) {

    int n = key.length();

    for (int i = 0; i <= (int)data.length() - n; i++) {

        if (data[i] == '1') {
            for (int j = 0; j < n; j++) {
                data[i + j] =
                    (data[i + j] == key[j]) ? '0' : '1';
            }
        }
    }

    return data.substr(data.length() - n + 1);
}

int main() {

    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET serverSocket, clientSocket;

    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in server;
    server.sin_family = AF_INET;
    server.sin_port = htons(8080);
    server.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket, (sockaddr*)&server, sizeof(server)) == SOCKET_ERROR) {
        cout << "Bind failed!\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    listen(serverSocket, 1);

    cout << "Waiting for sender...\n";

    clientSocket = accept(serverSocket, NULL, NULL);

    cout << "Sender connected!\n";

    char buffer[1024] = {0};
    string received = "";

    int bytes;

    while ((bytes = recv(clientSocket, buffer, sizeof(buffer), 0)) > 0) {
        received.append(buffer, bytes);

        if (received.find('\n') != string::npos)
            break;
    }

    if (bytes <= 0 || received.find('\n') == string::npos) {
        cout << "Connection error!\n";
    }
    else {

        received.erase(received.find('\n'));
        if (received.length() < 4) {
            cout << "Invalid packet length!\n";
            closesocket(clientSocket);
            closesocket(serverSocket);
            WSACleanup();
            return 1;
        }

        cout << "\nReceived Data: " << received;

        string remainder = divide(received, "1011");

        cout << "\nCRC Remainder: " << remainder;

        if (remainder == "000")
            cout << "\nNo Error Detected!";
        else
            cout << "\nError Detected!";

        cout << endl;
    }

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
