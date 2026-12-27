#include "../hpp/client.hpp"
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>
int main(int argc,char *argv[])
{
    try
    {
        if(argc != 3)
        {
            throw std::invalid_argument("Invalid arguments. Usage: <host> <port>");
        }
        Client client;
        client.connect(argv[1], argv[2]);
        std::thread io_thread([&client](){client.run();});
        constexpr float time = 0.1;
        this_thread::sleep_for(std::chrono::milliseconds(static_cast<int>(time*1000)));
        while (true)
        {
            std::string command;
            std::cout << ">";
            std::getline(std::cin, command);
            client.send_message(command + "\n",client.sslsocket);
        }
        if (io_thread.joinable())
        {
            io_thread.join();
        }
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error: " << e.what() << std::endl;
        return -1;
    }

    return 0;
}
