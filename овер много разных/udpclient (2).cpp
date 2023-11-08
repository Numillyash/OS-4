#define _CRT_SECURE_NO_WARNINGS
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/select.h>
#include <netdb.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <arpa/inet.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

int servGetErrorMessage(const char*, const int); // Функция для вывода последнего сообщения об ошибке
void addGetLinesFromFile(FILE*, char**); // Функция для считывания строк из файла в память
int servSendMessageBase(int, char*, unsigned int, struct sockaddr_in); // Функция для форматирования сообщения и его отправки на сервер
int recv_response(int s, char**, unsigned int, int*); // Функция для получения ответа от сервера и отметки отправленных сообщений

int servGetErrorMessage(const char* servErrorName, const int servSocket)
{
    int servErrorCode = errno;
    fprintf(stderr, "%s: socket #%d error: %d\n", servErrorName, servSocket, servErrorCode);
    return -1;
}

void addGetLinesFromFile(FILE* servSourceFile, char** servResultString)
{
    fseek(servSourceFile, 0, SEEK_SET);
    for (unsigned char i = 0; i < 101 && !feof(servSourceFile);)
    {
        char readBuffer[65536];
        fgets(readBuffer, 65536, servSourceFile);
        if (*readBuffer == '\n')
            continue;
        if (readBuffer[strlen(readBuffer) - 1] == '\n')
            readBuffer[strlen(readBuffer) - 1] = '\0';
        servResultString[i] = (char*)calloc(strlen(readBuffer) + 1, sizeof(char));
        strncpy(servResultString[i++], readBuffer, strlen(readBuffer));
        int check = fgetc(servSourceFile);
        if (check == EOF)
            break;
        fseek(servSourceFile, -1, SEEK_CUR);
    }
}

int servSendMessageBase(int servSocket, char* servMessageString, unsigned int servMessageNumber, struct sockaddr_in servSocketAddress)
{
    char sendBuffer[65536];
    memset(sendBuffer, '\0', 65536 * sizeof(char));
    union bigUNION { unsigned int Digit; char String[4]; }servBigUnionMessageNumber;
    servBigUnionMessageNumber.Digit = servMessageNumber;
    strncpy(sendBuffer, servBigUnionMessageNumber.String, 4);
    strncpy(sendBuffer + 4, servMessageString, 12);
    strncpy(sendBuffer + 16, servMessageString + 13, 12);
    sendBuffer[28] = (unsigned char)atoi(servMessageString + 26);
    sendBuffer[29] = (unsigned char)atoi(servMessageString + 29);
    sendBuffer[30] = (unsigned char)atoi(servMessageString + 32);
    strncpy(sendBuffer + 31, servMessageString + 35, strlen(servMessageString));
    socklen_t addrlen = sizeof(servSocketAddress);
    int servResultCode = sendto(servSocket, sendBuffer, (32 + strlen(servMessageString + 35)) * sizeof(char), MSG_NOSIGNAL, (struct sockaddr*)&servSocketAddress, addrlen);
    if (servResultCode < 0)
        return servGetErrorMessage("Send error", servSocket);
    return 0;
}

int recv_response(int s, char** servMessageStringBase, unsigned int numberShift, int* LinesCount)
{
    char datagram[80];
    memset(datagram, '\0', 80 * sizeof(char));
    struct timeval tv = { 0, 100 * 1000 };
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(s, &fds);
    int res = select(s + 1, &fds, 0, 0, &tv);
    if (res > 0)
    {
        struct sockaddr_in addr;
        socklen_t addrlen = sizeof(addr);
        int received = recvfrom(s, datagram, sizeof(datagram), 0, (struct sockaddr*)&addr, &addrlen);
        if (received <= 0)
            return servGetErrorMessage("recvfrom", s);
        unsigned int digBuf[20];
        memccpy(digBuf, datagram, 80, sizeof(char));
        for (int i = 0; i < 101; i++)
            if (digBuf[i] >= numberShift && digBuf[i] < numberShift + 101 && servMessageStringBase[digBuf[i] - numberShift] != NULL)
            {
                free(servMessageStringBase[digBuf[i] - numberShift]);
                servMessageStringBase[digBuf[i] - numberShift] = NULL;
                (*LinesCount)++;
            }
        return 0;
    }
    else
        return 1;
}

int main(int argc, char* argv[])
{
    char* argShift = strchr(argv[1], ':') + 1;
    char* argPort = (char*)calloc(6, sizeof(char));
    strncpy(argPort, argShift, strlen(argShift));
    char* argIP = (char*)calloc(16, sizeof(char));
    strncpy(argIP, argv[1], strlen(argv[1]) - (strlen(argShift) + 1));

    struct sockaddr_in servSocketAddress;
    memset(&servSocketAddress, 0, sizeof(servSocketAddress));
    servSocketAddress.sin_family = AF_INET;
    servSocketAddress.sin_port = htons(atoi(argPort));
    servSocketAddress.sin_addr.s_addr = inet_addr(argIP);

    int servSocket = socket(AF_INET, SOCK_DGRAM, 0);
    if (servSocket < 0)
        return servGetErrorMessage("Socket creation", servSocket);

    free(argPort);
    free(argIP);

    FILE* argFile = fopen(argv[2], "r");
    if (argFile == NULL)
        return servGetErrorMessage("File open error", servSocket);

    char* servMessageStringBase[101];
    memset(servMessageStringBase, '\0' , 101 * sizeof(char*));
    addGetLinesFromFile(argFile, servMessageStringBase);
    fclose(argFile);
    argFile = NULL;

    unsigned int numberShift = 1000 * atoi(argv[2] + 3);

    int LinesLimit = 0;
    for (int i = 0; i < 21 && servMessageStringBase[i] != NULL; i++)
        LinesLimit++;
    if (LinesLimit > 20)
        LinesLimit--;

    for (int LinesCount = 0;;)
    {
        for (unsigned int i = 0; i < 101; i++)
        {
            if (servMessageStringBase[i])
            {
                int result = 1;
                for (unsigned char j = 0; j < 5 && result == 1; j++)
                {
                    result = servSendMessageBase(servSocket, servMessageStringBase[i], numberShift + i, servSocketAddress);
                    if (result)
                        return result;
                    result = recv_response(servSocket, servMessageStringBase, numberShift, &LinesCount);
                }
            }
            if (LinesCount >= LinesLimit)
            {
                close(servSocket);
                return 0;
            }
        }
    }
}