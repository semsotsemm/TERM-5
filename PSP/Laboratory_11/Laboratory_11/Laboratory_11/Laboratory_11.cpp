#define _WIN32_WINNT 0x0501

#include <iostream>
#include <sstream>
#include <string>
#include <WinSock2.h>
#include <WS2tcpip.h>

#pragma comment(lib, "Ws2_32.lib")

using namespace std;

int main()
{
    const char* server_ip = "127.0.0.1";
    const char* server_port = "8000";
    const int buffer_size = 1024;

    WSADATA wsa_data;
    if (WSAStartup(MAKEWORD(2, 2), &wsa_data) != 0)
    {
        cout << "WSAStartup failed\n";
        return 1;
    }

    addrinfo hints = {};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;

    addrinfo* server_addr = nullptr;
    if (getaddrinfo(server_ip, server_port, &hints, &server_addr) != 0)
    {
        cout << "getaddrinfo failed\n";
        WSACleanup();
        return 1;
    }

    SOCKET listen_socket = socket(server_addr->ai_family, server_addr->ai_socktype, server_addr->ai_protocol);
    if (listen_socket == INVALID_SOCKET)
    {
        cout << "socket failed: " << WSAGetLastError() << '\n';
        freeaddrinfo(server_addr);
        WSACleanup();
        return 1;
    }

    int bind_result = bind(listen_socket, server_addr->ai_addr, static_cast<int>(server_addr->ai_addrlen));
    freeaddrinfo(server_addr);

    if (bind_result == SOCKET_ERROR || listen(listen_socket, SOMAXCONN) == SOCKET_ERROR)
    {
        cout << "bind/listen failed: " << WSAGetLastError() << '\n';
        closesocket(listen_socket);
        WSACleanup();
        return 1;
    }

    cout << "Server started at http://" << server_ip << ":" << server_port << '\n';

    char request_buffer[buffer_size];

    while (true)
    {
        SOCKET client_socket = accept(listen_socket, nullptr, nullptr);
        if (client_socket == INVALID_SOCKET)
        {
            cout << "accept failed: " << WSAGetLastError() << '\n';
            break;
        }

        int bytes_received = recv(client_socket, request_buffer, buffer_size - 1, 0);
        if (bytes_received > 0)
        {
            request_buffer[bytes_received] = '\0';

            ostringstream body;
            body << "<title>Test C++ HTTP Server</title>\n"
                << "<h1>Test page</h1>\n"
                << "<p>This is body of the test page...</p>\n"
                << "<h2>Request headers</h2>\n"
                << "<pre>" << request_buffer << "</pre>\n"
                << "<em><small>Test C++ HTTP Server</small></em>\n";
            string html_body = body.str();

            ostringstream response;
            response << "HTTP/1.1 200 OK\r\n"
                << "Content-Type: text/html; charset=utf-8\r\n"
                << "Content-Length: " << html_body.length() << "\r\n"
                << "\r\n"
                << html_body;
            string http_response = response.str();

            send(client_socket, http_response.c_str(), static_cast<int>(http_response.length()), 0);
        }

        closesocket(client_socket);
    }

    closesocket(listen_socket);
    WSACleanup();
    return 0;
}