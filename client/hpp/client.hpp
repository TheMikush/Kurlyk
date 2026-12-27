#pragma once
#include <boost/asio.hpp>
#include <boost/asio/ssl.hpp>
#include <iostream>
using namespace boost::asio;
using namespace boost::asio::ip;
using namespace std;
using namespace boost::asio::ssl;
typedef boost::asio::ssl::stream<boost::asio::ip::tcp::socket> ssl_socket;
class Client
{
private:
    boost::asio::io_context iocontext;
    ssl::context sslcontext;
    ssl_socket sslsocket;
    std::string buffer;
    friend int main(int argc,char *argv[]);
public:
    Client():sslcontext(ssl::context::tlsv13), sslsocket(iocontext, sslcontext){}
    ~Client()
    {
        iocontext.stop();
    }
    void run()
    {
        iocontext.run();
    }
    void recieve_message()
    {
        boost::asio::async_read_until(sslsocket, boost::asio::dynamic_buffer(buffer), '\n',
                                      [this](const boost::system::error_code& error, size_t bytes_transferred)
                                      {
                                          if (!error)
                                          {
                                              std::cout << buffer<<std::endl;
                                              buffer.erase(0, bytes_transferred);
                                              recieve_message();
                                          }
                                          else
                                          {
                                              std::cerr << "Recieve failed:" << error.message() << std::endl;
                                          }
                                      }
        );
    }
    void send_message(const std::string& message,ssl_socket& sslsocket)
    {
        boost::asio::async_write(sslsocket, boost::asio::buffer(message), [this,&sslsocket](const boost::system::error_code& error, size_t)
        {
            if (sslsocket.next_layer().is_open())
            {
                if (error)
                {
                    std::cerr << "Send failed: " << error.message() << std::endl;
                }
            }
            else
            {
                std::cout << "socket is closed" << std::endl;
            }
        }
        );
    }
    void connect(const std::string& host,const std::string& port)
    {
        boost::asio::ip::tcp::resolver resolve(iocontext);
        auto endpoint = resolve.resolve(host, port);
        boost::asio::async_connect(sslsocket.lowest_layer(), endpoint, [this,endpoint](const boost::system::error_code& error,const tcp::endpoint&)
        {
            if (!error)
            {
                std::cout << "Connect succesful" << std::endl;
                sslsocket.async_handshake(ssl_socket::client, [this](const boost::system::error_code& error)
                {
                    if (!error)
                    {
                        std::cout << "Handshake succesful" << std::endl;
                        recieve_message();

                    }
                    else
                    {
                        std::cerr << "Handshake failed:" << error.what()<<std::endl;
                    }
                }
                );
            }
            else
            {
                std::cerr << "Connection failed:" << error.what() << std::endl;
            }
        }
        );
    }
};

