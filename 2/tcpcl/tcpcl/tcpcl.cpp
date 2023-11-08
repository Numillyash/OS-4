#include <iostream>
#include <fstream>
#include <string>
#include <vector>

#include <cstdlib>
#include <ciso646>
#include <cstring>
#include <cstdint>

#ifdef _WIN32
#define _CRT_SECURE_NO_WARNINGS
#define WIN32_LEAN_AND_MEAN
#pragma comment(lib, "ws2_32.lib")
#include <Windows.h>
#include <WinSock2.h>
#include <WS2tcpip.h>
#endif

#define NO_MODE 0
#define PUT 1
#define GET 2

struct _time_t
{
    uint8_t hh, mm, ss;
};

struct data_t
{
    uint32_t num;
    std::string number1;
    std::string number2;
    _time_t time;
    std::string message;
};

struct client_t
{
    int32_t socket;
    sockaddr_in addr;
    uint8_t mode;
};

class server_t
{
private:
    int32_t ls;
    sockaddr_in addr;
    std::vector<client_t> clients;
    std::fstream file;
    bool stop;

    void close_connection(size_t index);
    void close_connections(void);
    void accept_connection(void);
    void print_connection(sockaddr_in addr);
    void write_string(std::string message);

    void put_mode(client_t& client);
    uint8_t recv_mode(client_t& client);
    data_t recv_data(client_t& client, bool& flag);
    void ntoh_data(data_t& data);
    void hton_data(data_t& data);
    std::string addr_to_string(sockaddr_in addr);
    std::string parse_time(_time_t& time);
    std::string data_to_string(data_t& data);

public:
    bool init(uint16_t port);
    int32_t handle_connections(void);
};

void server_t::write_string(std::string message)
{
    this->file.open("msg.txt", std::ifstream::app | std::ifstream::in | std::ifstream::out);
    this->file << message << std::endl;
    this->file.close();
}

std::string server_t::addr_to_string(sockaddr_in addr)
{
    char ip[NI_MAXHOST] = { 0 };
    char port[NI_MAXSERV] = { 0 };

    getnameinfo((sockaddr*)&addr, sizeof(addr), ip, sizeof(ip), port, sizeof(port), NI_NUMERICHOST | NI_NUMERICSERV);

    std::string ret = std::string(ip) + std::string(":") + std::string(port) + std::string(" ");
    return ret;
}

std::string server_t::parse_time(_time_t& time)
{
    std::string ret;

    if (time.hh < 10)
        ret += "0";
    ret += std::to_string((long long)time.hh);
    ret += ":";
    if (time.mm < 10)
        ret += "0";
    ret += std::to_string((long long)time.mm);
    ret += ":";
    if (time.ss < 10)
        ret += "0";
    ret += std::to_string((long long)time.ss);

    return ret;
}

std::string server_t::data_to_string(data_t& data)
{
    std::string ret;
    ret += data.number1;
    ret += " ";
    ret += data.number2;
    ret += " ";
    ret += parse_time(data.time);
    ret += " ";
    ret += data.message;
    return ret;
}

void server_t::ntoh_data(data_t& data)
{
    data.num = ntohl(data.num);
}

void server_t::hton_data(data_t& data)
{
    data.num = htonl(data.num);
}

void server_t::print_connection(sockaddr_in addr)
{
    char ip[NI_MAXHOST] = { 0 };
    char port[NI_MAXSERV] = { 0 };

    getnameinfo((sockaddr*)&addr, sizeof(addr), ip, sizeof(ip), port, sizeof(port), NI_NUMERICHOST | NI_NUMERICSERV);
    printf("Connection from %s:%s\n", ip, port);
}

void server_t::close_connection(size_t index)
{
    closesocket(this->clients[index].socket);
    this->clients.erase(this->clients.begin() + index);
}

void server_t::close_connections(void)
{
    for (size_t i = 0; i < this->clients.size(); i++)
        closesocket(this->clients[i].socket);
    closesocket(this->ls);

    WSACleanup();
}

void server_t::accept_connection(void)
{
    client_t client = { 0 };
    int socklen = sizeof(client.addr);

    client.socket = accept(this->ls, (sockaddr*)&client.addr, &socklen);

    print_connection(client.addr);
    clients.push_back(client);
}

uint8_t server_t::recv_mode(client_t& client)
{
    char mode[4] = { 0 };
    recv(client.socket, mode, 3, 0);

    if (std::string(mode) == std::string("put"))
        return PUT;
    else if (std::string(mode) == std::string("get"))
        return GET;
    else
        return NO_MODE;
}

data_t server_t::recv_data(client_t& client, bool& flag)
{
    data_t ret = { 0 };

    int rcv = recv(client.socket, (char*)&ret.num, sizeof(uint32_t), 0);

    if (rcv <= 0)
    {
        flag = false;
        return ret;
    }

    char number1[16] = { 0 };
    char number2[16] = { 0 };

    recv(client.socket, number1, sizeof(uint8_t) * 12, 0);
    recv(client.socket, number2, sizeof(uint8_t) * 12, 0);

    recv(client.socket, (char*)&ret.time.hh, sizeof(uint8_t), 0);
    recv(client.socket, (char*)&ret.time.mm, sizeof(uint8_t), 0);
    recv(client.socket, (char*)&ret.time.ss, sizeof(uint8_t), 0);

    ret.number1 = std::string(number1);
    ret.number2 = std::string(number2);

    ntoh_data(ret);

    while (true)
    {
        char buf = '!';
        int32_t rcv = recv(client.socket, &buf, sizeof(char), 0);

        if (buf == '\0' or rcv == -1)
            break;

        ret.message += buf;
    }

    if (ret.message == std::string("stop"))
        this->stop = true;

    return ret;
}

bool server_t::init(uint16_t port)
{
    memset(&this->addr, 0, sizeof(this->addr));

    this->stop = false;
    this->ls = socket(AF_INET, SOCK_STREAM, 0);

    if (this->ls < 0)
    {
        printf("Socket() error\n");
        return false;
    }

    this->addr.sin_family = AF_INET;
    this->addr.sin_port = htons(port);
    this->addr.sin_addr.s_addr = htonl(INADDR_ANY);

    u_long iMode = 0;
    if (ioctlsocket(this->ls, FIONBIO, &iMode) != NO_ERROR)
    {
        printf("Ioctlsocket() error\n");
        return false;
    }

    if (bind(this->ls, (sockaddr*)&this->addr, sizeof(this->addr)) < 0)
    {
        printf("Bind() error\n");
        return false;
    }

    if (listen(this->ls, 1) < 0)
    {
        printf("Listen() error\n");
        return false;
    }

    return true;
}

void server_t::put_mode(client_t& client)
{
    bool success = true;
    data_t data = recv_data(client, success);

    if (!success)
        return;

    std::string message = data_to_string(data);
    std::string addr = addr_to_string(client.addr);

    write_string(addr + message);
    send(client.socket, "ok", 2, 0);
}

int32_t server_t::handle_connections(void)
{
    const uint32_t amount_ = 128;
    uint32_t amount = 0;

    pollfd pfd[amount_ + 1] = { 0 };
    pfd[amount_].fd = this->ls;
    pfd[amount_].events = POLLIN;

    for (size_t i = 0; i < amount_; i++)
        pfd[i].events = POLLIN | POLLOUT;

    while (true)
    {
        int32_t status = WSAPoll(pfd, sizeof(pfd) / sizeof(pfd[0]), 1000);

        if (status == -1)
        {
            close_connections();
            printf("WSAPoll() error %d\n", WSAGetLastError());
            return EXIT_FAILURE;
        }

        if (status == 0)
            continue;

        if (pfd[amount_].revents & POLLIN)
        {
            accept_connection();
            size_t index_last_client = this->clients.size() - 1;

            pfd[amount].fd = this->clients[index_last_client].socket;
            amount += 1;
        }

        for (size_t i = 0; i < amount; i++)
        {
            if (pfd[i].revents & POLLIN)
            {
                if (clients[i].mode == NO_MODE)
                    clients[i].mode = recv_mode(clients[i]);

                if (clients[i].mode == PUT)
                    put_mode(clients[i]);
                else
                {
                    close_connections();
                    printf("Stop server...\n");
                    return EXIT_FAILURE;
                }

                if (this->stop == true)
                {
                    close_connections();
                    printf("Stop server...\n");
                    return EXIT_SUCCESS;
                }
            }
        }
    }

    return EXIT_SUCCESS;
}

int32_t main(int32_t argc, char** argv)
{
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    {
        printf("WSAStartup() error\n");
        return EXIT_FAILURE;
    }

    if (argc != 2)
        return EXIT_FAILURE;

    server_t server;
    uint16_t port = atoi(argv[1]);

    if (!server.init(port))
        return EXIT_FAILURE;

    printf("Listening port %d: \n", port);

    return server.handle_connections();
}