#define _CRT_SECURE_NO_WARNINGS
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/poll.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

const int SOCKET_AMOUNT = 64;
int putFlag = 0xFF;
int stopFlag = 0xFF;

void convertByteToNumber(char*, unsigned char); // Перевод байта в двухразрядное число десятичной системы счисления
int setOpenMode(int); // Перевод в неблокирующий режим
int getError(const char*, int); // Вывод сообщения о случившейся ошибке
void editData(int, char*); // Обработка полученной информации от клиента. Форматирование строки для вывода в файл

void convertByteToNumber(char finalNumber[2], unsigned char baseByte)
{
	finalNumber[0] = baseByte / 10 + 48;
	finalNumber[1] = baseByte % 10 + 48;
}

int setOpenMode(int numberSocket)
{
	int fcntlResult = fcntl(numberSocket, F_GETFL, 0);
	return fcntl(numberSocket, F_SETFL, fcntlResult | O_NONBLOCK);
}

int getError(const char* typeErrorString, int numberErrorSocket)
{
	int err = errno;
	fprintf(stderr, "Error type: %s. Socket #%d:\n", typeErrorString, err);
	return -1;
}

void editData(int numberSocket, char* recvBuffer)
{
	if (putFlag)
	{
		char putBuffer[4];
		memset(putBuffer, '\0', 4 * sizeof(char));
		recv(numberSocket, putBuffer, 3 * sizeof(char), MSG_NOSIGNAL);
		if ((putFlag = strncmp(putBuffer, "put", 3)))
			return;
	}
	recv(numberSocket, recvBuffer, 4 * sizeof(char), MSG_NOSIGNAL);

	recv(numberSocket, recvBuffer, 12 * sizeof(char), MSG_NOSIGNAL);
	recvBuffer[12] = ' ';

	recv(numberSocket, recvBuffer + 13, 12 * sizeof(char), MSG_NOSIGNAL);
	recvBuffer[25] = ' ';

	recv(numberSocket, recvBuffer + 26, sizeof(char), MSG_NOSIGNAL);
	convertByteToNumber(recvBuffer + 26, recvBuffer[26]);
	recvBuffer[28] = ':';

	recv(numberSocket, recvBuffer + 29, sizeof(char), MSG_NOSIGNAL);
	convertByteToNumber(recvBuffer + 29, recvBuffer[29]);
	recvBuffer[31] = ':';

	recv(numberSocket, recvBuffer + 32, sizeof(char), MSG_NOSIGNAL);
	convertByteToNumber(recvBuffer + 32, recvBuffer[32]);
	recvBuffer[34] = ' ';

	for (unsigned short i = 35;; i++)
	{
		recv(numberSocket, recvBuffer + i, sizeof(char), MSG_NOSIGNAL);
		if (recvBuffer[i] == '\0')
			break;
	}

	stopFlag = strcmp(recvBuffer + 35, "stop");
	send(numberSocket, "ok", 2 * sizeof(char), MSG_NOSIGNAL);
}

int main(int argc, char** argv)
{
	int ls = socket(AF_INET, SOCK_STREAM, 0);
	if (ls < 0)
		return getError("Socket creation", ls);

	setOpenMode(ls);

	struct sockaddr_in addr;
	memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_port = htons(atoi(argv[1]));
	addr.sin_addr.s_addr = htonl(INADDR_ANY);

	int socketLast = 0;
	int cs[SOCKET_AMOUNT] = { 0 };
	struct pollfd pfd[SOCKET_AMOUNT + 1];

	for (int i = 0; i < SOCKET_AMOUNT; i++)
	{
		pfd[i].fd = cs[i];
		pfd[i].events = POLLIN | POLLOUT;
	}
	pfd[SOCKET_AMOUNT].fd = ls;
	pfd[SOCKET_AMOUNT].events = POLLIN;
	if (bind(ls, (struct sockaddr*)&addr, sizeof(addr)) < 0)
		return getError("Binding", ls);
	if (listen(ls, 1) < 0)
		return getError("Listening", ls);

	while(stopFlag)
	{
		int ev_cnt = poll(pfd, sizeof(pfd) / sizeof(struct pollfd), 100);
		if (ev_cnt > 0)
		{
			for (int i = 0; i < SOCKET_AMOUNT; i++)
			{
				if (pfd[i].revents & POLLHUP || pfd[i].revents & POLLERR)
					close(pfd[i].fd);
				if (pfd[i].revents & POLLIN)
				{
					char recvbuf[65536];
					memset(recvbuf, '\0', 65536 * sizeof(char));
					editData(cs[i], recvbuf);
					if (*recvbuf != '\0')
					{
						FILE* output = fopen("msg.txt", "a+");
						unsigned int ip = ntohl(addr.sin_addr.s_addr);
						fprintf(output, "%d.%d.%d.%d:%d %s\n", (ip >> 24) & 0xff , (ip >> 16) & 0xff, (ip >> 8) & 0xff, ip & 0xff, atoi(argv[1]), recvbuf);
						fclose(output);
					}
				}
			}
			if (pfd[SOCKET_AMOUNT].revents & POLLIN)
			{
				socklen_t addrlen = sizeof(addr);
				int new_s = accept(ls, (struct sockaddr*)&addr, &addrlen);
				if (new_s < 0)
				{
					getError("Acception", ls);
					break;
				}
				setOpenMode(new_s);
				cs[socketLast] = new_s;
				pfd[socketLast].fd = new_s;
				socketLast++;
			}
		}
	}
	for (int i = 0; i < socketLast; i++)
		close(cs[i]);
	close(ls);
	return 0;
}