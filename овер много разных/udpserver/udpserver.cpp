#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <unistd.h>

#include <map>
#include <vector>
#include <string>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

using namespace std;

char buff[65536];
bool close_server = false;

map<string, time_t> last_visit_base; // DOP

void save_msg(int &sock, sockaddr_in &addr, map<string, vector<int> > &db)
{
    FILE *msg = fopen("msg.txt", "a");
    socklen_t len = sizeof(addr);
    int size = recvfrom(sock, buff, 65536, 0, (sockaddr*)&addr, &len);
    
    string client_id = inet_ntoa(addr.sin_addr);
    client_id += ":";
    client_id += to_string(ntohs(addr.sin_port));

    int id = ntohl(*(int*)buff);
	unsigned B = ntohl(*(int*)(buff + 10));

    fprintf(msg, "%s %02hhd:%02hhd:%02hhd %02hhd:%02hhd:%02hhd %u %s\n",
                    client_id.c_str(), buff[4], buff[5], buff[6], buff[7], buff[8], buff[9], B, buff + 14);
    
    if (!strcmp("stop", buff + 14))
        close_server = true;

    db[client_id].push_back(htonl(id));
    last_visit_base[client_id] = time(NULL); // DOP
    fclose(msg);
}

void send_answer(int &sock, sockaddr_in &addr, map<string, vector<int> > &db)
{
    string client_id = inet_ntoa(addr.sin_addr);
    client_id += ":";
    client_id += to_string(ntohs(addr.sin_port));

    sendto(sock, &db[client_id][0], db[client_id].size()*4, 0, (sockaddr*)&addr, sizeof(addr));
}

int main(int argc, char *argv[])
{
    short port1 = atoi(argv[1]);
    short port2 = atoi(argv[2]);

    map<string, vector<int> > database;

    int *sock = new int[port2 - port1 + 1];

    sockaddr_in addr;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_family = AF_INET;

    int max_fd = -1;

    for (int i = 0; i < port2 - port1 + 1; i++)
    {
        sock[i] = socket(AF_INET, SOCK_DGRAM, 0);
        addr.sin_port = htons(port1 + i);
        bind(sock[i], (sockaddr*)&addr, sizeof(addr));
        int fl = fcntl(sock[i], F_GETFL, 0);
        fcntl(sock[i], F_SETFL, fl | O_NONBLOCK);
        if (sock[i] > max_fd)
            max_fd = sock[i] + 1;
    }

    fd_set rfd;
    fd_set wfd;

    while (close_server == false)
    {
        FD_ZERO(&rfd);

        for (int i = 0; i < port2 - port1 + 1; i++)
            FD_SET(sock[i], &rfd);

        struct timeval tv = { 1, 0 };

        if (select(max_fd, &rfd, NULL, NULL, &tv) > 0) 
            for (int i = 0; i < port2 - port1 + 1; i++)
                if (FD_ISSET(sock[i], &rfd))
                {
                    memset(buff, 0, 65536);
                    sockaddr_in addr;
                    socklen_t len = sizeof(addr);
                    save_msg(sock[i], addr, database);
                    send_answer(sock[i], addr, database);
                }

        //printf("Timebase size: %d\n", last_visit_base.size());

        for (auto pair = last_visit_base.begin(); pair != last_visit_base.end();)
        {
            string client_id = pair->first;
            time_t last_visit = pair->second;
            pair++;
            if (last_visit < time(NULL) - 30)
            {
                printf("Client %s disconnected.\n", client_id.c_str());
                last_visit_base.erase(client_id);
            }

        }
    }

    for (int i = 0; i < port2 - port1 + 1; i++)
        close(sock[i]);
}
