#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <set>

#include <cstdlib>
#include <ciso646>
#include <cstring>
#include <cstdint>

#ifdef __linux__
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <fcntl.h>
#include <poll.h>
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

    data_t parse_line(std::string &line, uint32_t &num);
    _time_t parse_time(std::string time);
    void hton_data(data_t &data);
    void send_data(data_t &data);
    void recv_data(void);

public:
    bool init(const char *ip, uint16_t port);
    int32_t send_file(char *filename);
    void end(void);
};

bool client_t::init(const char *ip, uint16_t port)
{
    this->server.socket = socket(AF_INET, SOCK_STREAM, 0);

    if (this->server.socket < 0)
    {
        printf("Socket() error\n");
        return false;
    }

    this->server.addr.sin_family = AF_INET;
    this->server.addr.sin_port = htons(port);
    this->server.addr.sin_addr.s_addr = inet_addr(ip);

    int _connect = 0;
    socklen_t socklen = sizeof(this->server.addr);

    for (int i = 0; i < 10; i++)
    {
        _connect = connect(this->server.socket, (sockaddr *)&this->server.addr, socklen);
        if (_connect == 0)
            break;
    }

    if (_connect != 0)
        return false;

    return true;
}

void client_t::end(void)
{
    close(this->server.socket);
}

void client_t::hton_data(data_t &data)
{
    data.num = htonl(data.num);
}

_time_t client_t::parse_time(std::string time)
{
    _time_t ret = {0};
    ret.hh = atoi(time.substr(0, 2).c_str());
    ret.mm = atoi(time.substr(3, 5).c_str());
    ret.ss = atoi(time.substr(6, 8).c_str());
    return ret;
}

data_t client_t::parse_line(std::string &line, uint32_t &num)
{
    data_t ret = {0};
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

void client_t::send_data(data_t &data)
{
    send(this->server.socket, &data.num, sizeof(uint32_t), MSG_NOSIGNAL);

    send(this->server.socket, data.number1.c_str(), 12 * sizeof(uint8_t), MSG_NOSIGNAL);
    send(this->server.socket, data.number2.c_str(), 12 * sizeof(uint8_t), MSG_NOSIGNAL);

    send(this->server.socket, &data.time.hh, sizeof(uint8_t), MSG_NOSIGNAL);
    send(this->server.socket, &data.time.mm, sizeof(uint8_t), MSG_NOSIGNAL);
    send(this->server.socket, &data.time.ss, sizeof(uint8_t), MSG_NOSIGNAL);

    send(this->server.socket, data.message.c_str(), data.message.size() + 1, MSG_NOSIGNAL);
}

void client_t::recv_data(void)
{
    char recv_buf[3] = {0};
    recv(this->server.socket, recv_buf, 2, MSG_NOSIGNAL);
}

int32_t client_t::send_file(char *filename)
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
    send(this->server.socket, "put", 3, MSG_NOSIGNAL);

    while (std::getline(this->file, line))
    {
        if (line.empty())
            continue;
        data_t data = parse_line(line, amount_lines);
        send_data(data);

        amount_lines += 1;
    }

    for (uint32_t i = 0; i < amount_lines; i++)
        recv_data();

    end();
    return EXIT_SUCCESS;
}

int32_t main(int32_t argc, char **argv)
{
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
