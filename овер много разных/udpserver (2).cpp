#define _CRT_SECURE_NO_WARNINGS
#define _WINSOCK_DEPRECATED_NO_WARNINGS
#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <winsock2.h>
#include <iostream>
#include <stdio.h>
#include <stdlib.h>
#pragma comment(lib,"ws2_32.lib")

struct cli // —труктура, содержаща€ в себе
{
    sockaddr_in addr; // —труктуру дл€ определени€ ip-адреса и порта
    int Number[256]; // ћассив дл€ хранени€ номеров сообщений
    char* Messages[256]; // ћассив дл€ хранени€ сообщений
    int LastNumbers[20]; // ћассив дл€ хранени€ номеров последних 20 сообщений дл€ дальнейшей отправки
    int LastNumbersCount; // ѕеременную дл€ определени€ числа полученных сообщений от клиента 
};

void convertByteToNumber(char*, unsigned char); // ѕеревод байта в двухразр€дное число дес€тичной системы счислени€
int printFormatedMessage(struct cli, unsigned int); // ѕечать сообщени€, учет номера сообщени€
int formatReceivedMessage(struct cli*, unsigned int, char*, int); // ‘орматированние полученного сообщени€
int findClient(struct cli*, sockaddr_in, unsigned int); // ѕоиск клиента с соответствующими данными

void convertByteToNumber(char buff[3], unsigned char c)
{
    buff[0] = c / 10 + 48;
    buff[1] = c % 10 + 48;
}

int printFormatedMessage(struct cli clie, unsigned int mes_num)
{
    unsigned int netip = clie.addr.sin_addr.s_addr;
    unsigned int netport = htons(clie.addr.sin_port);
    FILE* File = fopen("msg.txt", "a+");
    fprintf(File, "%d.%d.%d.%d:%d %s\n", netip & 0xff, (netip >> 8) & 0xff, (netip >> 16) & 0xff, (netip >> 24) & 0xff, netport, clie.Messages[mes_num]);
    fclose(File);
    if (strcmp("stop", clie.Messages[mes_num] + 35) == 0)
        return 1;
    return 0;
}

int formatReceivedMessage(struct cli* clie, unsigned int clienumb, char* msg, int msglen)
{
    int num = msg[0] * 16777216 + msg[1] * 65536 + msg[2] * 256 + msg[3];
    int new_clie_num = 0;
    for (;; new_clie_num++)
    {
        if (num == clie[clienumb].Number[new_clie_num])
            return 0;
        if (clie[clienumb].Number[new_clie_num] != -1)
            continue;
        clie[clienumb].Number[new_clie_num] = num;
        break;
    }

    if (clie[clienumb].LastNumbersCount < 20)
        clie[clienumb].LastNumbers[clie[clienumb].LastNumbersCount++] = htonl(num);
    else
    {
        for (unsigned char i = 19; i > 0; i--)
            clie[clienumb].LastNumbers[i - 1] = clie[clienumb].LastNumbers[i];
        clie[clienumb].LastNumbers[19] = htonl (num);
    }

    clie[clienumb].Messages[new_clie_num] = (char*)calloc(sizeof(char), msglen + 4);
    clie[clienumb].Messages[new_clie_num][12] = ' ';
    clie[clienumb].Messages[new_clie_num][25] = ' ';
    clie[clienumb].Messages[new_clie_num][28] = ':';
    clie[clienumb].Messages[new_clie_num][31] = ':';
    clie[clienumb].Messages[new_clie_num][34] = ' ';
    strncpy(clie[clienumb].Messages[new_clie_num], msg + 4, 12);
    strncpy(clie[clienumb].Messages[new_clie_num] + 13, msg + 16, 12);
    convertByteToNumber(clie[clienumb].Messages[new_clie_num] + 26, msg[28]);
    convertByteToNumber(clie[clienumb].Messages[new_clie_num] + 29, msg[29]);
    convertByteToNumber(clie[clienumb].Messages[new_clie_num] + 32, msg[30]);
    strncpy(clie[clienumb].Messages[new_clie_num] + 35, msg + 31, strlen(msg + 31));
    return printFormatedMessage(clie[clienumb], new_clie_num);
}

int findClient(struct cli* clie, sockaddr_in addr, unsigned int size)
{
    for (int i = 0; i < size; i++)
        if (!memcmp(&clie[i].addr, &addr, sizeof(sockaddr))) 
            return i;
    return -1;
}

int main(int argc, char** argv)
{
    int from_port = atoi(argv[1]);
    int to_port = atoi(argv[2]);
    int range_port = to_port - from_port + 1;

    WSADATA wsa_data;
    WSAStartup(MAKEWORD(2, 2), &wsa_data);

    int* listen_sockets = (int*)calloc(to_port - from_port + 1, sizeof(int));
    struct sockaddr_in* listen_addresses = (struct sockaddr_in*)calloc(to_port - from_port + 1, sizeof(struct sockaddr_in));

    for (int i = 0; i < range_port; i++)
    {
        if ((listen_sockets[i] = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
        {
            for (int j = 0; j < i; j++)
                closesocket(listen_sockets[j]);
            free(listen_sockets);
            free(listen_addresses);
            WSACleanup();
            return 1;
        }
        u_long iMode = 0;
        ioctlsocket(listen_sockets[i], FIONBIO, &iMode);

        memset(&listen_addresses[i], 0, sizeof(listen_addresses[i]));
        listen_addresses[i].sin_family = AF_INET;
        listen_addresses[i].sin_port = htons(from_port + i);
        listen_addresses[i].sin_addr.s_addr = htonl(INADDR_ANY);

        if (bind(listen_sockets[i], (struct sockaddr*)&listen_addresses[i], sizeof(listen_addresses[i])))
            return 0;

        printf("Listening port: %d\n", from_port + i);
    }

    HANDLE event = WSACreateEvent();

    for (int i = 0; i < range_port; i++)
        WSAEventSelect(listen_sockets[i], event, FD_READ | FD_WRITE);

    struct cli* clie = NULL;
    int elemcount = 0;

    for (int time_to_stop = 0; !time_to_stop;)
        for (int i = 0; i < range_port; i++)
        {
            WSANETWORKEVENTS ne;
            WSAEnumNetworkEvents(listen_sockets[i], event, &ne);
            if (ne.lNetworkEvents & FD_READ)
            {
                sockaddr_in from;
                char rcvbuff[256];
                int fromlen = 256;
                memset(&from, 0, sizeof(sockaddr));
                int rcv = recvfrom(listen_sockets[i], rcvbuff, sizeof(rcvbuff), 0, (sockaddr*)&from, &fromlen);
                if (rcv > 0)
                {
                    int clinumb = findClient(clie, from, elemcount);
                    if (clinumb < 0)
                    {
                        clie = (struct cli*)realloc(clie, sizeof(struct cli) * (elemcount + 1));
                        memset(clie[elemcount].Number, -1, 256 * sizeof(int));
                        memset(clie[elemcount].LastNumbers, 2, 20 * sizeof(int));
                        clie[elemcount].LastNumbersCount = 0;
                        clie[elemcount].addr = from;
                        clinumb = elemcount++;
                        unsigned int port = ntohs(from.sin_port);
                        printf("New client: %d.%d.%d.%d:%d\n", from.sin_addr.s_addr & 0xFF, from.sin_addr.s_addr >> 8 & 0xFF, from.sin_addr.s_addr >> 16 & 0xFF, from.sin_addr.s_addr >> 24 & 0xFF, port);
                    }
                    time_to_stop = formatReceivedMessage(clie, clinumb, rcvbuff, rcv);
                    char* sendbuf = (char*)clie[clinumb].LastNumbers;
                    sendto(listen_sockets[i], sendbuf, clie[clinumb].LastNumbersCount * sizeof(int), 0, (sockaddr*)&(clie[clinumb].addr), sizeof(sockaddr));
                }
            }
        }

    for (int i = 0; i < range_port; i++)
        closesocket(listen_sockets[i]);
    free(listen_sockets);
    free(listen_addresses);
    return 0;
}