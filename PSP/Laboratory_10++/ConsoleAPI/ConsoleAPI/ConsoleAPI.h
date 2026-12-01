#pragma once
#include <string>
#include <windows.h>

class RemoteConsole
{
    private:
        HANDLE h_pipe;
        std::string pipe_name;

    public:
        RemoteConsole();
        ~RemoteConsole();

        bool Connect(const std::string& server_name = ".");

        bool SendCommand(const std::string& command, std::string& response);

        void Disconnect();
};