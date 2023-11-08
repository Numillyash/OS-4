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

struct client_t
{
    int32_t socket;
    sockaddr_in addr;
    uint32_t nums[20];
    uint32_t nums_count;
};

struct ls_t
{
    int32_t socket;
    sockaddr_in addr;
};

class server_t
{
private:
    std::vector<ls_t> lsockets;
    std::vector<client_t> clients;
    std::fstream file;
    bool stop;

    void close_connection(size_t index);
    void close_connections(void);
    void print_connection(sockaddr_in addr);
    void write_string(std::string message);

    void ntoh_data(data_t &data);
    void char_to_data(data_t &data, char *buf);
    size_t is_new_client(client_t &client);
    void send_nums(size_t &index_client);
    void put_mode(size_t &index_socket);
    data_t recv_data(size_t &index_socket, size_t &index_client, bool &flag);
    bool cli_has_msg(uint32_t &num, size_t &index_client);
    std::string addr_to_string(sockaddr_in addr);
    std::string parse_time(_time_t &time);
    std::string data_to_string(data_t &data);

public:
    bool init(uint16_t from, uint16_t to);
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
    char ip[NI_MAXHOST] = {0};
    char port[NI_MAXSERV] = {0};

    getnameinfo((sockaddr *)&addr, sizeof(addr), ip, sizeof(ip), port, sizeof(port), NI_NUMERICHOST | NI_NUMERICSERV);

    std::string ret = std::string(ip) + std::string(":") + std::string(port) + std::string(" ");
    return ret;
}

std::string server_t::data_to_string(data_t &data)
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

std::string server_t::parse_time(_time_t &time)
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

void server_t::ntoh_data(data_t &data)
{
    data.num = ntohl(data.num);
}

void server_t::print_connection(sockaddr_in addr)
{
    char ip[NI_MAXHOST] = {0};
    char port[NI_MAXSERV] = {0};

    getnameinfo((sockaddr *)&addr, sizeof(addr), ip, sizeof(ip), port, sizeof(port), NI_NUMERICHOST | NI_NUMERICSERV);
    printf("Connection from %s:%s\n", ip, port);
}

void server_t::close_connection(size_t index)
{
    close(this->clients[index].socket);
    this->clients.erase(this->clients.begin() + index);
}

void server_t::close_connections(void)
{
    for (size_t i = 0; i < this->clients.size(); i++)
        close(this->clients[i].socket);

    for (size_t i = 0; i < this->lsockets.size(); i++)
        close(this->lsockets[i].socket);
}

void server_t::char_to_data(data_t &data, char *buf)
{
    memcpy(&data.num, buf, sizeof(uint32_t));

    char number1[16] = {0};
    char number2[16] = {0};

    memcpy(number1, buf + 4, sizeof(uint8_t) * 12);
    memcpy(number2, buf + 16, sizeof(uint8_t) * 12);

    data.number1 = std::string(number1);
    data.number2 = std::string(number2);

    memcpy(&data.time.hh, buf + 28, sizeof(uint8_t));
    memcpy(&data.time.mm, buf + 29, sizeof(uint8_t));
    memcpy(&data.time.ss, buf + 30, sizeof(uint8_t));

    ntoh_data(data);

    data.message = std::string(buf + 31);
}

size_t server_t::is_new_client(client_t &client)
{
    size_t amount_clients = this->clients.size();

    for (size_t i = 0; i < amount_clients; i++)
    {
        if (memcmp(&client.addr, &this->clients[i].addr, sizeof(client.addr)) == 0)
            return i;
    }

    this->clients.push_back(client);
    return amount_clients;
}

bool server_t::cli_has_msg(uint32_t &num, size_t &index_client)
{
    for (uint8_t i = 0; i < this->clients[index_client].nums_count; i++)
        if (this->clients[index_client].nums[i] == num)
            return true;

    if (this->clients[index_client].nums_count >= 20)
    {
        for (uint8_t i = 19; i > 0; i--)
            this->clients[index_client].nums[i - 1] = this->clients[index_client].nums[i];

        this->clients[index_client].nums[19] = num;
    }
    else
        this->clients[index_client].nums[this->clients[index_client].nums_count++] = num;

    return false;
}

void server_t::send_nums(size_t &index_client)
{
    client_t client = this->clients[index_client];
    socklen_t socklen = sizeof(client.addr);

    uint32_t send_buf[20] = {0};

    for (uint8_t i = 0; i < 20; i++)
        send_buf[i] = htonl(client.nums[i]);

    sendto(client.socket, send_buf, 20 * 4, MSG_NOSIGNAL, (sockaddr *)&client.addr, socklen);
}

data_t server_t::recv_data(size_t &index_socket, size_t &index_client, bool &flag)
{
    data_t ret = {0};

    char *recv_buf = new char[65535];
    memset(recv_buf, 0, 65535);

    ls_t ls = this->lsockets[index_socket];

    client_t client = {0};
    socklen_t socklen = sizeof(client.addr);

    ssize_t rcv = recvfrom(ls.socket, recv_buf, 65535, MSG_NOSIGNAL, (sockaddr *)&client.addr, &socklen);

    if (rcv <= 0)
    {
        printf("Recvfrom() error\n");
        flag = false;
        return ret;
    }

    client.socket = ls.socket;
    char_to_data(ret, recv_buf);

    index_client = is_new_client(client);

    if (cli_has_msg(ret.num, index_client))
    {
        flag = false;
        return ret;
    }

    if (ret.message == std::string("stop"))
        this->stop = true;

    return ret;
}

bool server_t::init(uint16_t from, uint16_t to)
{
    this->stop = false;

    for (size_t i = 0; i < to - from; i++)
    {
        ls_t lsocket = {0};
        this->lsockets.push_back(lsocket);
    }

    for (size_t i = 0; i < this->lsockets.size(); i++)
    {
        this->lsockets[i].socket = socket(AF_INET, SOCK_DGRAM, 0);

        if (this->lsockets[i].socket < 0)
        {
            printf("Socket() error\n");
            return false;
        }

        this->lsockets[i].addr.sin_family = AF_INET;
        this->lsockets[i].addr.sin_port = htons(from + i);
        this->lsockets[i].addr.sin_addr.s_addr = htonl(INADDR_ANY);

        if (fcntl(this->lsockets[i].socket, F_SETFL, fcntl(this->lsockets[i].socket, F_GETFL, 0) | O_NONBLOCK) == -1)
        {
            printf("Fcntl() error\n");
            return false;
        }

        if (bind(this->lsockets[i].socket, (sockaddr *)&this->lsockets[i].addr, sizeof(this->lsockets[i].addr)) < 0)
        {
            printf("Bind() error\n");
            return false;
        }
    }

    return true;
}

void server_t::put_mode(size_t &index_socket)
{
    bool success = true;
    size_t index_client = 0;

    data_t data = recv_data(index_socket, index_client, success);

    if (!success)
        return;

    std::string message = data_to_string(data);
    std::string addr = addr_to_string(this->clients[index_client].addr);

    write_string(addr + message);

    send_nums(index_client);
}

int32_t server_t::handle_connections(void)
{
    size_t amount_sockets = this->lsockets.size();

    fd_set rfd;
    fd_set wfd;
    fd_set efd;
    struct timeval tv = {0, 100 * 1000};
    int nfds = this->lsockets[0].socket;

    while (true)
    {
        FD_ZERO(&rfd);
        FD_ZERO(&wfd);
        FD_ZERO(&efd);

        for (int i = 0; i < amount_sockets; i++)
        {
            FD_SET(this->lsockets[i].socket, &rfd);
            FD_SET(this->lsockets[i].socket, &wfd);
            FD_SET(this->lsockets[i].socket, &efd);
            if (nfds < this->lsockets[i].socket)
                nfds = this->lsockets[i].socket;
        }

        if (select(nfds + 1, &rfd, &wfd, &efd, &tv) <= 0)
            continue;

        for (size_t i = 0; i < amount_sockets; i++)
        {
            if (FD_ISSET(this->lsockets[i].socket, &rfd))
            {
                put_mode(i);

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

int32_t main(int32_t argc, char **argv)
{
    if (argc != 3)
        return EXIT_FAILURE;

    server_t server;

    uint16_t from = atoi(argv[1]);
    uint16_t to = atoi(argv[2]);

    if (!server.init(from, to))
        return EXIT_FAILURE;

    printf("Listening ports from %d to %d...\n", from, to);

    return server.handle_connections();
}