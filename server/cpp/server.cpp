#include "../hpp/server.hpp"
int main(int argc,char *argv[])
{
    try
    {
        if(argc != 2)
        {
            throw std::invalid_argument("Invalid arguments. Usage : <port>");
        }
        Server server((uint16_t)atoi(argv[1]));
        server.run();
    }
    catch (std::exception& e)
    {
        std::cerr << "Exception: " << e.what() << std::endl;
        return -1;
    }
    return 0;
}
