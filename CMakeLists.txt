cmake_minimum_required(VERSION 3.16)

project(kurlyk LANGUAGES CXX VERSION 1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(kurlyk-client client/cpp/client.cpp)
add_executable(kurlyk-server server/cpp/server.cpp)

find_package(OpenSSL REQUIRED)
find_package(SQLite3 REQUIRED)
find_package(Boost REQUIRED)
find_package(Threads REQUIRED)

target_link_libraries(kurlyk-server PRIVATE
    OpenSSL::SSL
    OpenSSL::Crypto
    SQLite::SQLite3
     Boost::headers
    Threads::Threads
)
target_link_libraries(kurlyk-client PRIVATE
    OpenSSL::SSL
    OpenSSL::Crypto
    SQLite::SQLite3
     Boost::headers
    Threads::Threads
)

install(TARGETS kurlyk-client kurlyk-server RUNTIME DESTINATION bin)
