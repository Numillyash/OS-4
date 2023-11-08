
#include <iostream>
#include <fstream>
#include <string>
#include <vector>

#include <cstdlib>
#include <ciso646>
#include <cstring>
#include <cstdint>

#ifdef _WIN32
#define _WINSOCK_DEPRECATED_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#define WIN32_LEAN_AND_MEAN
#pragma comment(lib, "ws2_32.lib")
#include <Windows.h>
#include <WinSock2.h>
#include <WS2tcpip.h>
#endif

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

struct server_t
{
    int32_t socket;
    sockaddr_in addr;
};

class client_t
{
private:
    server_t server;
    uint8_t mode;
    std::ifstream file;

    data_t parse_line(std::string& line, uint32_t& num);
    _time_t parse_time(std::string time);
    void hton_data(data_t& data);
    void send_data(data_t& data);
    void recv_data(int32_t* data);

public:
    bool init(const char* ip, uint16_t port);
    int32_t send_file(char* filename);
    void end(void);
};

bool client_t::init(const char* ip, uint16_t port)
{
    this->server.socket = socket(AF_INET, SOCK_DGRAM, 0);

    if (this->server.socket < 0)
    {
        printf("Socket() error\n");
        return false;
    }

    this->server.addr.sin_family = AF_INET;
    this->server.addr.sin_port = htons(port);
    this->server.addr.sin_addr.s_addr = inet_addr(ip);

    return true;
}

void client_t::end(void)
{
    closesocket(this->server.socket);
    WSACleanup();
}

void client_t::hton_data(data_t& data)
{
    data.num = htonl(data.num);
}

_time_t client_t::parse_time(std::string time)
{
    _time_t ret = { 0 };
    ret.hh = atoi(time.substr(0, 2).c_str());
    ret.mm = atoi(time.substr(3, 5).c_str());
    ret.ss = atoi(time.substr(6, 8).c_str());
    return ret;
}

data_t client_t::parse_line(std::string& line, uint32_t& num)
{
    data_t ret = { 0 };
    size_t del = line.find(' ');
    std::string number1 = line.substr(0, del);
    del = line.find(' ');
    std::string number2 = line.substr(del + 1, line.find(' ', del + 1) - del);
    del = line.find(' ', del + 1);
    std::string time = line.substr(del + 1, line.find(' ', del + 1) - del);
    del = line.find(' ', del + 1);
    std::string message = line.substr(del + 1, line.size());

    ret.num = num;
    ret.number1 = number1;
    ret.number2 = number2;
    ret.time = parse_time(time);
    ret.message = message;
    hton_data(ret);

    return ret;
}

void client_t::send_data(data_t& data)
{
    int socklen = sizeof(this->server.addr);
    char send_buf[65535] = { 0 };

    memcpy(send_buf, &data.num, sizeof(uint32_t));
    memcpy(send_buf + 4, data.number1.c_str(), 12 * sizeof(uint8_t));
    memcpy(send_buf + 16, data.number2.c_str(), 12 * sizeof(uint8_t));

    memcpy(send_buf + 28, &data.time.hh, sizeof(uint8_t));
    memcpy(send_buf + 29, &data.time.mm, sizeof(uint8_t));
    memcpy(send_buf + 30, &data.time.ss, sizeof(uint8_t));

    memcpy(send_buf + 31, data.message.c_str(), data.message.size());

    sendto(this->server.socket, send_buf,
        31 + data.message.size() + 1, 0, (sockaddr*)&this->server.addr, socklen);
}

void client_t::recv_data(int32_t* data)
{
    fd_set fds;
    timeval tv = { 0, 100 * 1000 };
    FD_ZERO(&fds);
    FD_SET(server.socket, &fds);

    int ret = select(server.socket + 1, &fds, NULL, NULL, &tv);

    if (ret <= 0)
        return;

    sockaddr_in from = { 0 };
    socklen_t from_len = sizeof(from);

    int32_t recv_buf[20] = { 0 };
    int rcv = recvfrom(server.socket, (char*)recv_buf, 20 * sizeof(int32_t), 0, (sockaddr*)&from, &from_len);

    if (rcv <= 0)
        return;

    memcpy(data, recv_buf, 20 * 4);

    for (int i = 0; i < 20; i++)
        data[i] = ntohl(data[i]);
}

int32_t client_t::send_file(char* filename)
{
    this->file.open(filename);

    if (!this->file.is_open())
    {
        printf("File.open() error\n");
        end();
        return EXIT_FAILURE;
    }

    std::string line;
    uint32_t amount_lines = 0;
    int32_t nums[20] = { 0 };

    while (true)
    {
        amount_lines = 0;

        while (std::getline(this->file, line))
        {
            if (line.empty())
                continue;
            data_t data = parse_line(line, amount_lines);

            send_data(data);
            recv_data(nums);

            amount_lines += 1;
        }

        if (nums[0] == 19 or nums[0] == amount_lines - 1)
            break;
    }

    end();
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

    if (argc != 3 and argc != 4)
        return EXIT_FAILURE;

    std::string ip_port = std::string(argv[1]);
    size_t delim = ip_port.find(':');

    std::string ip = ip_port.substr(0, delim);
    std::string port = ip_port.substr(delim + 1, ip_port.size());

    client_t client;
    std::cout << ip << ":" << port << std::endl;

    client.init(ip.c_str(), atoi(port.c_str()));

    return client.send_file(argv[2]);
}
