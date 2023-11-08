#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <set>

#include <cstdlib>
#include <ciso646>
#include <cstring>
#include <cstdint>

#include <time.h>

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
    std::fstream file;

    void ntoh_data(data_t &data);
    std::string parse_time(_time_t &time);
    std::string addr_to_string(sockaddr_in addr);
    std::string data_to_string(data_t &data);
    bool recv_data(data_t &data);
    void write_string(std::string message);

public:
    bool init(const char *ip, uint16_t port);
    int32_t recv_file(char *filename);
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

void client_t::write_string(std::string message)
{
    this->file << message << std::endl;
}

std::string client_t::addr_to_string(sockaddr_in addr)
{
    char ip[NI_MAXHOST] = {0};
    char port[NI_MAXSERV] = {0};

    getnameinfo((sockaddr *)&addr, sizeof(addr), ip, sizeof(ip), port, sizeof(port), NI_NUMERICHOST | NI_NUMERICSERV);

    std::string ret = std::string(ip) + std::string(":") + std::string(port) + std::string(" ");
    return ret;
}

void client_t::ntoh_data(data_t &data)
{
    data.num = ntohl(data.num);
}

std::string client_t::parse_time(_time_t &time)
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

std::string client_t::data_to_string(data_t &data)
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

bool client_t::recv_data(data_t &data)
{
    int32_t rcv = recv(this->server.socket, &data.num, sizeof(uint32_t), MSG_NOSIGNAL);

    if (rcv <= 0)
        return false;

    char number1[16] = {0};
    char number2[16] = {0};

    recv(this->server.socket, number1, sizeof(uint8_t) * 12, MSG_NOSIGNAL);
    recv(this->server.socket, number2, sizeof(uint8_t) * 12, MSG_NOSIGNAL);

    recv(this->server.socket, (char *)&data.time.hh, sizeof(uint8_t), MSG_NOSIGNAL);
    recv(this->server.socket, (char *)&data.time.mm, sizeof(uint8_t), MSG_NOSIGNAL);
    recv(this->server.socket, (char *)&data.time.ss, sizeof(uint8_t), MSG_NOSIGNAL);

    data.number1 = std::string(number1);
    data.number2 = std::string(number2);

    while (true)
    {
        char buf = '!';
        int32_t rcv = recv(this->server.socket, &buf, sizeof(char), MSG_NOSIGNAL);

        if (buf == '\0' or rcv == -1)
            break;

        data.message += buf;
    }

    return true;
}

uint64_t to_ms(timespec *tm)
{
    return ((unsigned long)tm->tv_sec * 1000 +
            (unsigned long)tm->tv_nsec / 1000000);
}

int32_t client_t::recv_file(char *filename)
{
    this->file.open(filename, std::ifstream::app | std::ifstream::in | std::ifstream::out);

    send(this->server.socket, "get", 3, MSG_NOSIGNAL);

    pollfd pfd = {0};
    pfd.fd = this->server.socket;
    pfd.events = POLLIN | POLLRDHUP;

    while (true)
    {
        int32_t status = poll(&pfd, 1, 0);

        switch (status)
        {
        case -1:
            printf("Poll() error %d\n", errno);
            end();
            return EXIT_FAILURE;
        case 0:
            break;
        default:
            while (pfd.revents & POLLIN)
            {
                data_t data = {0};
                if (!recv_data(data))
                    break;
                ntoh_data(data);

                std::string message = data_to_string(data);
                std::string addr = addr_to_string(this->server.addr);

                write_string(addr + message);
            }

            if (pfd.revents & POLLRDHUP)
            {
                printf("File has been uploaded\n");
                end();
                return EXIT_SUCCESS;
            }
            break;
        }
    }

    end();
    return EXIT_FAILURE;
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

    return client.recv_file(argv[3]);
}
