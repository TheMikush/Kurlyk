#pragma once
#include <boost/asio.hpp>
#include <boost/thread.hpp>
#include <boost/asio/ssl.hpp>
#include <sqlite3.h>
#include <iostream>
#include <vector>
#include <string>
#include <functional>
#include <memory>
#include <map>
#include <mutex>
#include <thread>
#include <boost/smart_ptr/enable_shared_from_this.hpp>
#include <set>
class DataBase
{
private:
    sqlite3* db;
    std::mutex db_mutex;
public:
    void execute(const std::string& query)
    {
        std::lock_guard<std::mutex> lock(db_mutex);
        char* err_msg = nullptr;
        int result = sqlite3_exec(db, query.c_str(), nullptr, nullptr, &err_msg);
        if (result != SQLITE_OK)
        {
            std::cerr << "SQL Error: " << err_msg << std::endl;
            sqlite3_free(err_msg);
        }
    }
    DataBase(const std::string& db_name)
    {
        if (sqlite3_open(db_name.c_str(), &db))
        {
            throw std::runtime_error("Failed to open file database");
        }
        execute("CREATE TABLE IF NOT EXISTS users (id INTEGER PRIMARY KEY AUTOINCREMENT, username TEXT UNIQUE, password TEXT, isOnline TEXT)");
        execute("CREATE TABLE IF NOT EXISTS messages (id INTEGER PRIMARY KEY AUTOINCREMENT, sender TEXT, receiver TEXT, message TEXT)");
        execute("CREATE TABLE IF NOT EXISTS groups (name TEXT UNIQUE)");
    }
    bool addUser(const std::string& username, const std::string& password)
    {
        std::lock_guard<std::mutex> lock(db_mutex);
        const char* query = "INSERT INTO users (username, password, isOnline) VALUES (?, ?, 'false')";
        sqlite3_stmt* stmt;
        if (sqlite3_prepare_v2(db, query, -1, &stmt, nullptr) == SQLITE_OK)
        {
            sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 2, password.c_str(), -1, SQLITE_TRANSIENT);
            if (sqlite3_step(stmt) == SQLITE_DONE)
            {
                sqlite3_finalize(stmt);
                return true;
            }
        }
        sqlite3_finalize(stmt);
        return false;
    }
    bool authnticateUser(const std::string& username, const std::string& password)
    {
        std::lock_guard<std::mutex> lock(db_mutex);
        const char* query = "SELECT username, password FROM users WHERE username = ? AND password = ?";
        sqlite3_stmt* stmt;
        if (sqlite3_prepare_v2(db, query, -1, &stmt, nullptr) == SQLITE_OK)
        {
            sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 2, password.c_str(), -1, SQLITE_TRANSIENT);
            if (sqlite3_step(stmt) == SQLITE_ROW)
            {
                sqlite3_finalize(stmt);
                return true;
            }
        }
        sqlite3_finalize(stmt);
        return false;
    }
    bool deleteUser(const std::string& username, const std::string& password)
    {
        std::lock_guard<std::mutex> lock(db_mutex);
        const char* checkQuery = "SELECT id FROM users WHERE username = ? AND password = ?";
        sqlite3_stmt* checkStmt;
        if (sqlite3_prepare_v2(db, checkQuery, -1, &checkStmt, nullptr) == SQLITE_OK)
        {
            sqlite3_bind_text(checkStmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(checkStmt, 2, password.c_str(), -1, SQLITE_TRANSIENT);
            if (sqlite3_step(checkStmt) == SQLITE_ROW)
            {
                sqlite3_finalize(checkStmt);
                const char* deleteQuery = "DELETE FROM users WHERE username = ? AND password = ?";
                sqlite3_stmt* deleteStmt;
                if (sqlite3_prepare_v2(db, deleteQuery, -1, &deleteStmt, nullptr) == SQLITE_OK)
                {
                    sqlite3_bind_text(deleteStmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);
                    sqlite3_bind_text(deleteStmt, 2, password.c_str(), -1, SQLITE_TRANSIENT);
                    if (sqlite3_step(deleteStmt) == SQLITE_DONE)
                    {
                        sqlite3_finalize(deleteStmt);
                        return true;
                    }

                    sqlite3_finalize(deleteStmt);
                }
            }
            else
            {
                sqlite3_finalize(checkStmt);
                return false;
            }
        }
        return false;
    }
    bool changePassword(const std::string& username, const std::string& password, const std::string& newpassword)
    {
        std::lock_guard<std::mutex> lock(db_mutex);
        const char* query = "UPDATE users SET password = ? WHERE username = ? AND password = ?";
        sqlite3_stmt* stmt;
        if (sqlite3_prepare_v2(db, query, -1, &stmt, nullptr) == SQLITE_OK)
        {
            sqlite3_bind_text(stmt, 1, newpassword.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 2, username.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 3, password.c_str(), -1, SQLITE_TRANSIENT);
            if (sqlite3_step(stmt) == SQLITE_DONE)
            {
                sqlite3_finalize(stmt);
                return true;
            }
        }
        sqlite3_finalize(stmt);
        return false;
    }
    void setUserOnline(const std::string& username, bool isOnline)
    {
        std::lock_guard<std::mutex> lock(db_mutex);
        const char* query = "UPDATE users SET isOnline = ? WHERE username = ?";
        sqlite3_stmt* stmt;
        if (sqlite3_prepare_v2(db, query, -1, &stmt, nullptr) == SQLITE_OK)
        {
            std::string status = isOnline ? "true" : "false";
            sqlite3_bind_text(stmt, 1, status.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 2, username.c_str(), -1, SQLITE_TRANSIENT);

            sqlite3_step(stmt);
        }
        sqlite3_finalize(stmt);
    }
    void addMessage(const std::string& sender, const std::string& receiver, const std::string& message)
    {
        std::lock_guard<std::mutex> lock(db_mutex);
        const char* query = "INSERT INTO messages (sender, receiver, message) VALUES (?, ?, ?)";
        sqlite3_stmt* stmt;
        if (sqlite3_prepare_v2(db, query, -1, &stmt, nullptr) == SQLITE_OK)
        {
            sqlite3_bind_text(stmt, 1, sender.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 2, receiver.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 3, message.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_step(stmt);
        }
        sqlite3_finalize(stmt);
    }
    std::vector<std::string> getMessages(const std::string& sender, const std::string& receiver)
    {
        std::lock_guard<std::mutex> lock(db_mutex);
        std::vector<std::string> messages;
        const char* query = "SELECT message FROM messages WHERE (sender = ? AND receiver = ?) OR (sender = ? AND receiver = ?)";
        sqlite3_stmt* stmt;
        if (sqlite3_prepare_v2(db, query, -1, &stmt, nullptr) == SQLITE_OK)
        {
            sqlite3_bind_text(stmt, 1, sender.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 2, receiver.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 3, receiver.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 4, sender.c_str(), -1, SQLITE_TRANSIENT);


            while (sqlite3_step(stmt) == SQLITE_ROW)
            {
                messages.push_back(std::string(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0))));
            }
        }
        sqlite3_finalize(stmt);
        return messages;
    }
    std::set<std::string> getUsers()
    {
        std::lock_guard<std::mutex> lock(db_mutex);
        std::set<std::string> users;
        const char* query = "SELECT username FROM users WHERE isOnline = 'true'";
        sqlite3_stmt* stmt;
        if (sqlite3_prepare_v2(db, query, -1, &stmt, nullptr) == SQLITE_OK)
        {
            while (sqlite3_step(stmt) == SQLITE_ROW)
            {
                users.insert(std::string(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0))));
            }
        }
        sqlite3_finalize(stmt);
        return users;
    }
    bool getUser(std::string& username)
    {
        std::lock_guard<std::mutex> lock(db_mutex);
        const char* query = "SELECT username FROM users WHERE username = ?";
        sqlite3_stmt* stmt;
        if (sqlite3_prepare_v2(db, query, -1, &stmt, nullptr) == SQLITE_OK)
        {
            sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);
            if (sqlite3_step(stmt) == SQLITE_ROW)
            {
                sqlite3_finalize(stmt);
                return true;
            }
        }
        sqlite3_finalize(stmt);
        return false;
    }
    bool checkUserOnOnline(const std::string& username)
    {
        std::lock_guard<std::mutex> lock(db_mutex);
        const char* query = "SELECT IsOnline FROM users WHERE username = ? AND IsOnline = 'true'";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(db, query, -1, &stmt, nullptr) != SQLITE_OK)
        {
            std::cerr << "Failed to prepare statement: " << sqlite3_errmsg(db) << std::endl;
            return false;
        }
        sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);
        bool is_online = false;
        if (sqlite3_step(stmt) == SQLITE_ROW)
        {
            is_online = true;
        }
        sqlite3_finalize(stmt);

        return is_online;
    }
    bool isValidGroupName(const std::string& name)
    {
        std::lock_guard<std::mutex> lock(db_mutex);
        for (char c : name)
        {
            if (!isalnum(c) && c != '_')
            {
                return false;
            }
        }
        return !name.empty();
    }
    std::string escapeIdentifier(const std::string& identifier)
    {
        return "\"" + identifier + "\"";
    }
    void createGroup(const std::string& group_name)
    {
        if (!isValidGroupName(group_name))
        {
            throw std::invalid_argument("Invalid group name");
        }
        if (tableExists(group_name))
        {
            throw std::runtime_error("Group already exists");
        }
        if (group_name.empty())
        {
            throw std::runtime_error("Name empty");
            return;
        }
        std::string query = "CREATE TABLE " + escapeIdentifier(group_name) + " (group_member TEXT, messages TEXT, Notification INTEGER)";
        char* err_msg = nullptr;


        int result = sqlite3_exec(db, query.c_str(), nullptr, nullptr, &err_msg);
        if (result != SQLITE_OK)
        {
            std::string error_message = "Failed to create group: ";
            if (err_msg)
            {
                error_message += err_msg;
                sqlite3_free(err_msg);
            }
            else
            {
                error_message += "Unknown error";
            }
            throw std::runtime_error(error_message);
        }
    }
    bool EnterToGroup(const std::string& username, const std::string& name_of_group)
    {
        std::lock_guard<std::mutex> lock(db_mutex);
        std::string query = "INSERT INTO " + name_of_group + " (group_member, Notification) VALUES (?, ?)";
        sqlite3_stmt* stmt;
        if (sqlite3_prepare_v2(db, query.c_str(), -1, &stmt, nullptr) != SQLITE_OK)
        {
            std::cerr << "Failed to prepare statement: " << sqlite3_errmsg(db) << std::endl;
            return false;
        }
        sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(stmt, 2, 0);
        if (sqlite3_step(stmt) != SQLITE_DONE)
        {
            std::cerr << "Failed to execute statement: " << sqlite3_errmsg(db) << std::endl;
            sqlite3_finalize(stmt);
            return false;
        }
        sqlite3_finalize(stmt);
        return true;
    }
    bool tableExists(const std::string& tableName)
    {
        std::lock_guard<std::mutex> lock(db_mutex);
        std::string query = "SELECT name FROM sqlite_master WHERE type='table' AND name=?";
        sqlite3_stmt* stmt;
        if (sqlite3_prepare_v2(db, query.c_str(), -1, &stmt, nullptr) != SQLITE_OK)
        {
            std::cerr << "Failed to prepare statement: " << sqlite3_errmsg(db) << std::endl;
            return false;
        }
        sqlite3_bind_text(stmt, 1, tableName.c_str(), -1, SQLITE_TRANSIENT);
        bool exists = (sqlite3_step(stmt) == SQLITE_ROW);
        sqlite3_finalize(stmt);
        return exists;
    }
    bool IsInTheGroup(const std::string& username, const std::string& name_of_group)
    {
        std::lock_guard<std::mutex> lock(db_mutex);
        std::string query = "SELECT group_member FROM " + name_of_group + " WHERE group_member = ?";
        sqlite3_stmt* stmt;
        if (sqlite3_prepare_v2(db, query.c_str(), -1, &stmt, nullptr) != SQLITE_OK)
        {
            std::cerr << "Failed to prepare statement: " << sqlite3_errmsg(db) << std::endl;
            return false;
        }
        sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);
        bool result = (sqlite3_step(stmt) == SQLITE_ROW);
        sqlite3_finalize(stmt);
        return result;
    }
    bool addMessageToGroup(const std::string& name_of_group, const std::string& message,std::string& sender)
    {
        std::lock_guard<std::mutex> lock(db_mutex);
        std::string query = "INSERT INTO " + name_of_group + " (messages,group_member) VALUES (?,?)";
        sqlite3_stmt* stmt;


        if (sqlite3_prepare_v2(db, query.c_str(), -1, &stmt, nullptr) != SQLITE_OK)
        {
            std::cerr << "Failed to prepare statement: " << sqlite3_errmsg(db) << std::endl;
            return false;
        }
        sqlite3_bind_text(stmt, 1, message.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, sender.c_str(), -1, SQLITE_TRANSIENT);
        if (sqlite3_step(stmt) != SQLITE_DONE)
        {
            std::cerr << "Failed to execute statement: " << sqlite3_errmsg(db) << std::endl;
            sqlite3_finalize(stmt);
            return false;
        }
        sqlite3_finalize(stmt);
        return true;
    }
    void Notification(const std::string& username, bool be, const std::string& name_of_group)
    {
        std::lock_guard<std::mutex> lock(db_mutex);
        std::string query = "UPDATE " + name_of_group + " SET Notification = ? WHERE group_member = ?";
        sqlite3_stmt* stmt;
        if (sqlite3_prepare_v2(db, query.c_str(), -1, &stmt, nullptr) == SQLITE_OK)
        {
            sqlite3_bind_int(stmt, 1, be ? 1 : 0);
            sqlite3_bind_text(stmt, 2, username.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_step(stmt);
            sqlite3_finalize(stmt);
        }
        else
        {
            std::cerr << "Failed to prepare statement: " << sqlite3_errmsg(db) << std::endl;
        }
    }

    bool IsNotification(const std::string& username, const std::string& name_of_group)
    {
        std::lock_guard<std::mutex> lock(db_mutex);
        std::string query = "SELECT Notification FROM " + name_of_group + " WHERE group_member = ?";
        sqlite3_stmt* stmt;
        if (sqlite3_prepare_v2(db, query.c_str(), -1, &stmt, nullptr) == SQLITE_OK)
        {
            sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);
            if (sqlite3_step(stmt) == SQLITE_ROW)
            {
                bool result = (sqlite3_column_int(stmt, 0) == 1);
                sqlite3_finalize(stmt);
                return result;
            }
            sqlite3_finalize(stmt);
        }
        else
        {
            std::cerr << "Failed to prepare statement: " << sqlite3_errmsg(db) << std::endl;
        }
        return false;
    }
    bool exitFromGroup(const std::string& username, const std::string& group_name)
    {
        if (!tableExists(group_name))
        {
            std::cerr << "Table " << group_name << " does not exist." << std::endl;
            return false;
        }
        std::string query = "DELETE FROM " + escapeIdentifier(group_name) + " WHERE group_member = ?";
        sqlite3_stmt* stmt = nullptr;
        {
            std::lock_guard<std::mutex> lock(db_mutex);
            if (sqlite3_prepare_v2(db, query.c_str(), -1, &stmt, nullptr) != SQLITE_OK)
            {
                std::cerr << "Failed to prepare statement: " << sqlite3_errmsg(db) << std::endl;
                return false;
            }
            sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);
            if (sqlite3_step(stmt) != SQLITE_DONE)
            {
                std::cerr << "Failed to execute statement: " << sqlite3_errmsg(db) << std::endl;
                sqlite3_finalize(stmt);
                return false;
            }
            sqlite3_finalize(stmt);
        }
        return true;
    }
    std::vector<std::string> getGroupMessages(const std::string& group_name)
    {
        std::vector<std::string> messages;
        if (!tableExists(group_name))
        {
            std::cerr << "Table " << group_name << " does not exist." << std::endl;
            return messages;
        }
        std::string query = "SELECT messages FROM " + escapeIdentifier(group_name);
        sqlite3_stmt* stmt = nullptr;
        {
            std::lock_guard<std::mutex> lock(db_mutex);
            if (sqlite3_prepare_v2(db, query.c_str(), -1, &stmt, nullptr) != SQLITE_OK)
            {
                std::cerr << "Failed to prepare statement: " << sqlite3_errmsg(db) << std::endl;
                return messages;
            }

            while (sqlite3_step(stmt) == SQLITE_ROW)
            {
                const char* message = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
                if (message)
                {
                    messages.push_back(std::string(message));
                }
                else
                {
                    std::cerr << "Warning: NULL value in messages column." << std::endl;
                }
            }
            sqlite3_finalize(stmt);
        }
        return messages;
    }
    std::set<std::string> getGroups()
    {
        std::lock_guard<std::mutex> lock(db_mutex);
        std::set<std::string> groups;
        const char* query = "SELECT name FROM sqlite_master WHERE type='table' AND name NOT LIKE 'sqlite_%'";
        sqlite3_stmt* stmt;
        if (sqlite3_prepare_v2(db, query, -1, &stmt, nullptr) == SQLITE_OK)
        {
            while (sqlite3_step(stmt) == SQLITE_ROW)
            {
                std::string group_name(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0)));
                if (group_name != "users" && group_name != "messages" && group_name != "groups")
                {
                    groups.insert(group_name);
                }
            }
            sqlite3_finalize(stmt);
        }
        else
        {
            std::cerr << "Failed to prepare statement: " << sqlite3_errmsg(db) << std::endl;
        }
        return groups;
    }
    std::set<std::string> getUsersFromGroup(const std::string& group)
    {
        std::set<std::string> users;

        if (group.empty())
        {
            std::cerr << "Group name is empty." << std::endl;
            return users;
        }
        std::lock_guard<std::mutex> lock(db_mutex);
        std::string query = "SELECT group_member FROM " + escapeIdentifier(group);
        sqlite3_stmt* stmt = nullptr;

        if (sqlite3_prepare_v2(db, query.c_str(), -1, &stmt, nullptr) == SQLITE_OK)
        {
            while (sqlite3_step(stmt) == SQLITE_ROW)
            {
                const char* user = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
                if (user)
                {
                    users.insert(std::string(user));
                }
                else
                {
                    std::cerr << "Warning: NULL value in group_member column." << std::endl;
                }
            }
            sqlite3_finalize(stmt);
        }
        else
        {
            std::cerr << "Failed to prepare statement: " << sqlite3_errmsg(db) << std::endl;
        }

        return users;
    }
    void IntoGroups(std::string& group)
    {
        std::lock_guard<std::mutex> lock(db_mutex);
        std::string query = "INSERT INTO groups (name) VALUES(?)";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(db, query.c_str(), -1, &stmt,nullptr)==SQLITE_OK)
        {
            sqlite3_bind_text(stmt, 1, group.c_str(), -1, SQLITE_TRANSIENT);
            if (sqlite3_step(stmt) == SQLITE_DONE) { std::cout << "Create group->" << group << std::endl; }
            else
            {
                std::cout << "Error sqlite3_step into IntoGroups()";
            }
        }
        else
        {
            std::cout << "Error prepare into IntoGroups()";
        }
        sqlite3_finalize(stmt);
    }
    bool DeleteGroup(const std::string& group)
    {
        if (group.empty())
        {
            std::cerr << "Error: Group name is empty." << std::endl;
            return false;
        }
        if (!tableExists(group))
        {
            std::cerr << "Error: Table " << group << " does not exist." << std::endl;
            return false;
        }
        std::lock_guard<std::mutex> lock(db_mutex);
        std::string query = "DROP TABLE " + escapeIdentifier(group);
        sqlite3_stmt* stmt = nullptr;


        if (sqlite3_prepare_v2(db, query.c_str(), -1, &stmt, nullptr) != SQLITE_OK)
        {
            std::cerr << "Failed to prepare statement: " << sqlite3_errmsg(db) << std::endl;
            return false;
        }
        if (sqlite3_step(stmt) != SQLITE_DONE)
        {
            std::cerr << "Failed to delete group " << group << ": " << sqlite3_errmsg(db) << std::endl;
            sqlite3_finalize(stmt);
            return false;
        }
        sqlite3_finalize(stmt);
        return true;
    }
};
class USERS:public std::enable_shared_from_this<USERS>
{
private:
    std::shared_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>> ssl_socket;
public:
    USERS(std::shared_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>> socket):ssl_socket(socket){}
    ~USERS() {}
    USERS() {}
    USERS& operator=(std::shared_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>> socket)
    {
        ssl_socket = std::move(socket);
        return *this;
    }

    std::string ReturnIpAddress() const
    {
        if (ssl_socket)
        {
            try
            {
                return ssl_socket->next_layer().remote_endpoint().address().to_string();
            }
            catch (const std::exception& e)
            {
                std::cerr << "Error getting IP address: " << e.what() << std::endl;
            }
        }
        else
        {
            std::cerr << "Ssl_socket is not initialized" << std::endl;
        }
        return "";
    }

    void ReadDataFromUser(std::function<void(std::string&, std::shared_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>>)> process_command,
                          std::function<void(std::shared_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>>)> handle_disconnect)
    {
        if (!ssl_socket)
        {
            std::cerr << "Ssl_socket is not initialized" << std::endl;
            return;
        }
        auto self = shared_from_this();
        ssl_socket->async_handshake(boost::asio::ssl::stream_base::server,
                                    [this, self, process_command, handle_disconnect](const boost::system::error_code& error)
                                    {
                                        if (!error)
                                        {
                                            auto buffer = std::make_shared<std::string>();
                                            boost::asio::async_read_until(*ssl_socket, boost::asio::dynamic_buffer(*buffer), '\n',
                                                                          [this, self, buffer, process_command, handle_disconnect](const boost::system::error_code& error, size_t bytes_transferred)
                                                                          {
                                                                              if (!error)
                                                                              {
                                                                                  std::string request = buffer->substr(0, bytes_transferred - 1);
                                                                                  buffer->erase(0, bytes_transferred);
                                                                                  process_command(request, ssl_socket);
                                                                                  ReadDataFromUser(process_command, handle_disconnect);
                                                                              }
                                                                              else
                                                                              {
                                                                                  if (error == boost::asio::error::eof)
                                                                                  {
                                                                                      std::cerr << "Connection closed by client." << std::endl;
                                                                                  }
                                                                                  else
                                                                                  {
                                                                                      std::cerr << "Read failed: " << error.message() << std::endl;
                                                                                  }
                                                                                  handle_disconnect(ssl_socket);
                                                                              }
                                                                          });
                                        }
                                        else
                                        {
                                            std::cerr << "Handshake failed: " << error.message() << std::endl;
                                            handle_disconnect(ssl_socket);
                                        }
                                    });
    }


    std::shared_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>> ReturnSslSocket() const
    {
        return ssl_socket;
    }
};
class Server
{
private:
    boost::asio::io_context io_context;
    boost::asio::ssl::context ssl_context;
    boost::asio::ip::tcp::acceptor acceptor;
    DataBase db;
    std::unordered_map<std::string, std::function<void(std::istringstream&, std::shared_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>>)>> commands;
    std::unordered_map<std::string, std::shared_ptr<USERS>> active_users;
    std::unordered_map<std::string, std::string> user_to_group;
    std::mutex active_users_mutex;
    std::vector<std::shared_ptr<USERS>> users;
    std::string buffer;
    std::unordered_map<std::string, std::function<void(std::istringstream&, std::shared_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>>)>> make_commands();
    std::shared_ptr<boost::asio::streambuf> sbuffer = std::make_shared<boost::asio::streambuf>();
public:
    Server(uint16_t port):acceptor(io_context, boost::asio::ip::tcp::endpoint(boost::asio::ip::tcp::v4(), port)), db("DataBase.db"), ssl_context(boost::asio::ssl::context::tlsv13)
    {
#ifdef _WIN32_
        setlocale(LC_ALL, "Ru");
        system("color 02");
#endif
        ssl_context.use_certificate_file("cert.pem", boost::asio::ssl::context::pem);
        ssl_context.use_private_key_file("key.pem", boost::asio::ssl::context::pem);
        commands = make_commands();
        initialization_user_to_group();
        start_accept();
    }
    void run();
    void start_accept();
    void send_response(const  std::shared_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>>& sock, const std::string& response);
    void handle_disconnect(const std::shared_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>>& sock);
    void process_command(const std::string& request, const std::shared_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>>& sock);
    void initialization_user_to_group();
};
void Server::initialization_user_to_group()
{
    auto groups = db.getGroups();
    std::vector<std::set<std::string>> map;
    for (auto group : groups)
    {
        if (!group.empty())
        {
            std::set<std::string> users = db.getUsersFromGroup(group);
            map.push_back(users);
            std::cout << "grpup:" << group << " (users: " << users.size() << ")" << std::endl;
        }
        else
        {
            std::cout << "group is empty" << std::endl;
        }
    }
    for (size_t i = 0; i < groups.size(); ++i)
    {
        auto group = *std::next(groups.begin(), i);
        std::cout << "Processing group: " << group << std::endl;


        for (const auto& user : map[i])
        {
            user_to_group[user] = group;
            std::cout << user << "->" << group << std::endl;
        }
    }
}
void Server::run()
{
    std::vector<std::thread> threads;
    for (unsigned int i = 0; i < std::thread::hardware_concurrency(); ++i)
    {
        threads.emplace_back([this]() {io_context.run(); });
    }
    for (auto& thread : threads)
    {
        if (thread.joinable())
        {
            thread.join();
        }
    }
}
void Server::start_accept()
{
    auto socket = std::make_shared<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>>(io_context, ssl_context);
    acceptor.async_accept(socket->next_layer(), [this, socket](const boost::system::error_code& error)
    {
        if (!error)
        {
            std::shared_ptr<USERS> user = std::make_shared<USERS>(socket);
            std::thread([this, user]()
            {
                try
                {
                    {
                        std::lock_guard<std::mutex> lock(active_users_mutex);
                        users.push_back(user);
                    }
                    user->ReadDataFromUser(
                        [this](std::string& request, std::shared_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>> sock)
                        {
                            process_command(request, sock);
                        },
                        [this](std::shared_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>> sock)
                        {
                            handle_disconnect(sock);
                        });
                }
                catch (const std::exception& e)
                {
                    {
                        std::lock_guard<std::mutex> lock(active_users_mutex);
                        users.erase(std::remove_if(users.begin(), users.end(),
                                                   [user](const std::shared_ptr<USERS>& u) { return u == user; }), users.end());
                    }
                    std::cerr << "Error in client thread: " << e.what() << std::endl;
                }
            }).detach();
        }
        else
        {
            std::cerr << "Accept error: " << error.message() << std::endl;
        }
        start_accept();
    });
}
void Server::send_response(const  std::shared_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>>& sock, const std::string& response)
{
    if (sock->next_layer().is_open())
    {
        boost::asio::async_write(*sock, boost::asio::buffer(response),
                                 [this, sock](const boost::system::error_code& error, size_t)
                                 {
                                     if (error)
                                     {
                                         std::cerr << "Send failed: " << error.message() << std::endl;
                                         handle_disconnect(sock);
                                     }
                                 });
    }
    else
    {
        sock->next_layer().close();
        std::cerr << "Socket is closed. Cannot send response." << std::endl;
    }
}
void Server::handle_disconnect(const std::shared_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>>& sock)
{
    std::lock_guard<std::mutex> lock(active_users_mutex);
    for (auto it = active_users.begin(); it != active_users.end(); )
    {
        if (it->second->ReturnSslSocket() == sock)
        {
            db.setUserOnline(it->first, false);
            it = active_users.erase(it);
            break;
        }
        else
        {
            ++it;
        }
    }
    users.erase(std::remove_if(users.begin(), users.end(),
                               [sock](const std::shared_ptr<USERS>& user) { return user->ReturnSslSocket() == sock; }), users.end());
}
void Server::process_command(const std::string& request, const std::shared_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>>& sock)
{

    std::istringstream iss(request);
    std::string command;
    iss >> command;
    if (commands.find(command) != commands.end())
    {
        commands[command](iss, sock);
        return;
    }
    std::string sender;
    for (auto& entry : active_users)
    {
        if (entry.second->ReturnSslSocket() == sock)
        {
            sender = entry.first;
            break;
        }
    }
    if (sender.empty() || user_to_group.find(sender) == user_to_group.end() || user_to_group[sender].empty())
    {
        send_response(sock, "Unknown command or you are not in a group\n");
        return;
    }

    std::string group = user_to_group[sender];
    for (auto& entry : active_users)
    {
        if (user_to_group[entry.first] == group && db.IsNotification(entry.first, group) && active_users[entry.first]->ReturnSslSocket() != sock)
        {
            send_response(active_users[entry.first]->ReturnSslSocket(), request + "->" + sender  + '\n');
        }
    }
    db.addMessageToGroup(group, request,sender);
}
std::unordered_map<std::string, std::function<void(std::istringstream&, std::shared_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>>)>> Server::make_commands()
{
    std::unordered_map<std::string, std::function<void(std::istringstream&, std::shared_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>>)>> command_map;
    command_map["REGISTER"] = [this](std::istringstream& iss, const std::shared_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>>& sock)
        {
        std::string username, password;
        iss >> username >> password;
        if (!username.empty() && !password.empty())
        {
            if (db.addUser(username, password))
            {
                send_response(sock, "Registration successful\n");
            }
            else
            {
                send_response(sock, "Username already exists\n");
            }
        }
        else
        {
            send_response(sock, "Invalid username or password\n");
        }
        };
    command_map["LOGIN"] = [this](std::istringstream& iss, const std::shared_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>>& sock)
        {
            std::string username, password;
            iss >> username >> password;
            if (db.authnticateUser(username, password))
            {
                std::lock_guard<std::mutex> lock(active_users_mutex);
                auto it = std::find_if(users.begin(), users.end(), [sock](const std::shared_ptr<USERS>& user)
                {
                    return user->ReturnIpAddress() == sock->lowest_layer().remote_endpoint().address().to_string();
                });
                if (it != users.end())
                {
                    active_users[username] = *it;
                    users.erase(it);
                    db.setUserOnline(username, true);
                    send_response(sock, "Login successful\n");
                    std::cout << "User " << username << " logged in." << std::endl;
                }
                else
                {
                    send_response(sock, "User not found in connected users\n");
                    std::cerr << "User not found in connected users." << std::endl;
                }
            }
            else
            {
                send_response(sock, "Login failed\n");
                std::cerr << "Login failed for user " << username << std::endl;
            }
        };
        command_map["USERS"] = [this](std::istringstream& iss, const std::shared_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>>& sock)
        {
            std::set<std::string> names = db.getUsers();
            if (!names.empty())
            {
                std::string response = "Users online:\n";
                for (auto name : names)
                {
                    std::this_thread::sleep_for(std::chrono::seconds(1));
                    send_response(sock, name + '\n');
                }
            }
            else
            {
                send_response(sock, "No users online\n");
            }
        };

        command_map["SEND"] = [this](std::istringstream& iss, const std::shared_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>>& sock)
        {
            std::string username, message;
            iss >> username;
            std::getline(iss, message);
            std::string sender;
            for (auto& entry : active_users)
            {
                if (entry.second->ReturnSslSocket() == sock)
                {
                    sender = entry.first;
                    break;
                }
            }
            if (sender.empty())
            {
                send_response(sock, "Error: Sender not found.\n");
                return;
            }

            if (!db.getUser(username))
            {
                send_response(sock, "There is no such user.\n");
                return;
            }
            if (db.checkUserOnOnline(username))
            {
                std::string formatted_message = message + "->" + sender;
                send_response(active_users[username]->ReturnSslSocket(), formatted_message + "\n");
                db.addMessage(sender, username, formatted_message);
            }
            else
            {
                std::string formatted_message = message + '\n';
                db.addMessage(sender, username, formatted_message);
                send_response(sock, "User is offline.\n");
            }
        };
        command_map["GET_MESSAGES"] = [this](std::istringstream& iss, const std::shared_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>>& sock)
        {
            std::string username;
            std::string sender;
            iss >> username;
            for (auto& entry : active_users)
            {
                if (entry.second->ReturnSslSocket() == sock)
                {
                    sender = entry.first;
                    break;
                }
            }
            if (sender.empty())
            {
                send_response(sock, "Error: Sender not found.\n");
                return;
            }
            std::vector<std::string> ChatStory = db.getMessages(sender, username);
            if (!ChatStory.empty())
            {
                for (const std::string& message : ChatStory)
                {
                    send_response(sock, message + "\n");
                }
            }
            else
            {
                send_response(sock, "No messages found.\n");
            }
        };
        command_map["DELETE_ACCOUNT"] = [this](std::istringstream& iss, const std::shared_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>>& sock)
        {
            std::string username, password;
            iss >> username >> password;
            if (db.deleteUser(username, password))
            {
                send_response(sock, "Account deleted successful\n");
            }
            else
            {
                send_response(sock, "Error\n");
            }
        };
        command_map["CHANGE_PASSWORD"] = [this](std::istringstream& iss, const std::shared_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>>& sock)
        {
            std::string username, password, newpassword;
            iss >> username >> password >> newpassword;
            if (db.changePassword(username, password, newpassword))
            {
                send_response(sock, "Successfully changed the password\n");
            }
            else
            {
                send_response(sock, "Error\n");
            }
        };
        command_map["CREATE_GROUP"] = [this](std::istringstream& iss, const std::shared_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>>& sock)
        {
            std::string name_of_group;
            iss >> name_of_group;
            try
            {
                db.createGroup(name_of_group);
                db.IntoGroups(name_of_group);
                send_response(sock, "Create successful\n");
            }
            catch (const std::exception& e)
            {
                send_response(sock, "Error: " + std::string(e.what()) + "\n");

            }
        };
        command_map["ENTER_TO_GROUP"] = [this](std::istringstream& iss, const std::shared_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>>& sock)
        {
            std::string name_of_group, sender;
            iss >> name_of_group;
            bool user_found = false;
            for (auto& entry : active_users)
            {
                if (entry.second->ReturnSslSocket() == sock)
                {
                    sender = entry.first;
                    user_found = true;
                    break;
                }
            }
            if (!user_found)
            {
                send_response(sock, "Error: User not found\n");
                return;
            }
            if (!db.tableExists(name_of_group))
            {
                send_response(sock, "Error: Group does not exist\n");
                return;
            }
            if (db.EnterToGroup(sender, name_of_group))
            {
                send_response(sock, "Entered successful\n");
                user_to_group[sender] = name_of_group;
            }
            else
            {
                send_response(sock, "Error: Failed to enter group\n");
            }
        };
        command_map["ENABLE_NOTIFICATION"] = [this](std::istringstream& iss, const std::shared_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>>& sock)
        {
            std::string sender;
            for (auto& entry : active_users)
            {
                if (entry.second->ReturnSslSocket() == sock)
                {
                    sender = entry.first;
                    break;
                }
            }
            db.Notification(sender, true, user_to_group[sender]);
        };
        command_map["DISABLE_NOTIFICATION"] = [this](std::istringstream& iss, const std::shared_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>>& sock)
        {
            std::string sender;
            for (auto& entry : active_users)
            {
                if (entry.second->ReturnSslSocket() == sock)
                {
                    sender = entry.first;
                    break;
                }
            }
            db.Notification(sender, false, user_to_group[sender]);
        };
        command_map["LIST_GROUPS"] = [this](std::istringstream& iss, const std::shared_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>>& sock)
        {
            std::set<std::string> groups = db.getGroups();
            if (!groups.empty())
            {
                for (const auto& group : groups)
                {
                    std::this_thread::sleep_for(std::chrono::seconds(1));
                    send_response(sock, group + "\n");
                }
            }
            else
            {
                send_response(sock, "No groups found\n");
            }
        };
        command_map["GET_GROUP_MESSAGES"] = [this](std::istringstream& iss, const std::shared_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>>& sock)
        {
            std::string group_name;
            iss >> group_name;
            std::vector<std::string> messages = db.getGroupMessages(group_name);
            if (!messages.empty()) {
                for (const auto& message : messages)
                {
                    std::this_thread::sleep_for(std::chrono::seconds(1));
                    send_response(sock, message + "\n");
                }
            }
            else
            {
                send_response(sock, "No messages found\n");
            }
        };
        command_map["EXIT_FROM_GROUP"] = [this](std::istringstream& iss, const std::shared_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>>& sock)
        {
            std::string group_name;
            iss >> group_name;
            std::string sender;
            for (auto& entry : active_users)
            {
                if (entry.second->ReturnSslSocket() == sock)
                {
                    sender = entry.first;
                    break;
                }
            }
            db.exitFromGroup(sender, group_name);
        };
        command_map["DELETE_GROUP"] = [this](std::istringstream& iss, const std::shared_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>>& sock)
        {

            std::string group,key_word;
            iss >> group >> key_word;
            if (key_word == "get_root_rights")
            {
                db.DeleteGroup(group);
                send_response(sock, "Delete successful\n");
            }
            else
            {
                send_response(sock, "You don't have a right\n");
            }
        };
        return command_map;
}
