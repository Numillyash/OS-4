#define WIN32_LEAN_AND_MEAN
#define _WINSOCK_DEPRECATED_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <winsock2.h>
#include <stdio.h>
#include <malloc.h>
#include <stdlib.h>
#include <fcntl.h>

#pragma comment(lib, "ws2_32.lib") 

#define MSG_MAX_LEN 4096

struct Msg {
	int index;
	char number1[13];
	char number2[13];
	unsigned char hours;
	unsigned char minutes;
	unsigned char seconds;
	char* text;
	int text_len;
};

struct {
	struct Msg* all_messages;
	int count;
	int head;
} queue = { 0, 0, 0 };

void error(const char* msg)
{
	int err = WSAGetLastError();
	fprintf(stderr, "%s: socket error: %d\n", msg, err);
	exit(-1);
}

bool check_message(char* msg)
{
	char pattern[] = "+7XXXXXXXXXX +7XXXXXXXXXX XX:XX:XX ";
	int msg_len = strlen(msg);

	if (msg_len < 36)
	{
		printf("Message too short (%d symbols)\n", msg_len);
		return false;
	}

	for (int i = 0; i < sizeof(pattern) - 1; i++)
	{
		if (pattern[i] == 'X')
			if (msg[i] <= '9' && msg[i] >= '0');
			else
			{
				printf("Problem at position %d. Excpected digit, but '%c' given.\n", i, msg[i]);
				return false;
			}
		else
			if (msg[i] != pattern[i])
			{
				printf("Problem at position %d. Excpected '%c', but '%c' given.\n", i, pattern[i], msg[i]);
				return false;
			}
	}
	return true;
}

char* read_line(FILE* file, int* strlen)
{
	char* buff = (char*)calloc(512, sizeof(char));
	int buff_size = 512;
	int len = 0;

	while (buff[len] = fgetc(file))
		if (buff[len] == '\n')
		{
			buff[++len] = 0;
			break;
		}
		else if (buff[len] == EOF)
		{
			if (len == 0)
			{
				free(buff);
				return NULL;
			}
			buff[len++] = 0;
			break;
		}
		else if (++len >= buff_size)
		{
			buff_size *= 2;
			buff = (char*)realloc(buff, buff_size);
		}
	*strlen = len;
	return buff;
}

void read_messages(char* INPUT_FILE)
{
	FILE* file = fopen(INPUT_FILE, "r");

	queue.count = 2;
	queue.all_messages = (struct Msg*)malloc(2 * sizeof(struct Msg));


	while (1)
	{
		int len = 0;
		char* line = read_line(file, &len);

		if (!line) break;
		if (*line == '\n')
		{
			free(line);
			continue;
		}
		if (!check_message(line))
		{
			free(line);
			continue;
		}

		struct Msg* m = &queue.all_messages[queue.head];
		sscanf(line, "%s %s %d:%d:%d", &m->number1, &m->number2,
			&m->hours, &m->minutes,
			&m->seconds);

		char* text_start = line + 35;
		m->text_len = len - 35;

		if (text_start[m->text_len - 1] == '\n')
			m->text_len--;

		m->text = (char*)malloc(m->text_len + 1);
		strncpy(m->text, text_start, m->text_len);
		m->text[m->text_len] = 0;
		m->index = queue.head++;

		if (queue.head == queue.count)
		{
			queue.count *= 2;
			queue.all_messages = (struct Msg*)realloc(queue.all_messages, queue.count * sizeof(struct Msg));
		}
		printf("Msg: %s\n", m->text);
		free(line);
	}
	fclose(file);
}

void split_ip_port(char* input, char** ip, int* port)
{
	*ip = input;
	char* splitter = strchr(input, ':');
	*splitter++ = 0;
	*port = atoi(splitter);
}

int main(int argc, char* argv[])
{
	char* ip;
	int port;
	split_ip_port((char*)argv[1], &ip, &port);


	WSADATA wsa_data;
	int sock;
	struct sockaddr_in addr;
	memset(&addr, 0, sizeof(addr));

	if (WSAStartup(MAKEWORD(2, 2), &wsa_data))
		error("WSA Startup failed");

	sock = socket(AF_INET, SOCK_STREAM, 0);

	if (sock < 0)
		error("Socket creating failed");

	addr.sin_family = AF_INET;
	addr.sin_port = htons(port);
	addr.sin_addr.s_addr = inet_addr(ip);

	unsigned long mode = 1;
	ioctlsocket(sock, FIONBIO, &mode);
	fd_set fdset;

	struct timeval tv;

	printf("Trying to connect...\n");
	char so_error = -1;
	int code = connect(sock, (struct sockaddr*)&addr, sizeof(addr));

	for (unsigned char i = 0; i < 10; i++)
	{
		tv.tv_sec = 0;
		tv.tv_usec = 100000;
		FD_ZERO(&fdset);
		FD_SET(sock, &fdset);
		if (select(sock + 1, NULL, &fdset, NULL, &tv) == 1)
		{

			int len = sizeof so_error;

			getsockopt(sock, SOL_SOCKET, SO_ERROR, &so_error, &len);

			if (so_error == 0) break;
		}
	}

	mode = 0;
	ioctlsocket(sock, FIONBIO, &mode);
	if (so_error != 0)
		error("Troubles with connection");
	printf("Connected...\n");
	code = send(sock, "put", 3, 0);
	if (code <= 0)
		error("Put is not sent");

	read_messages(argv[2]);

	for (int i = 0; i < queue.head; i++)
	{
		struct Msg* m = &queue.all_messages[i];
		char* msg_body = (char*)calloc(m->text_len + 33, sizeof(char));

		memset(msg_body, 0, m->text_len + 33);

		int index_net = htonl(m->index);
		memcpy(msg_body, &index_net, sizeof(int));
		memcpy(msg_body + 4, m->number1, 12);
		memcpy(msg_body + 16, m->number2, 12);
		memcpy(msg_body + 28, &m->hours, 1);
		memcpy(msg_body + 29, &m->minutes, 1);
		memcpy(msg_body + 30, &m->seconds, 1);
		memcpy(msg_body + 31, m->text, m->text_len + 1);


		int sent = 0;
		while (sent < (32 + m->text_len))
		{
			int send_res = send(sock, msg_body + sent, 32 + m->text_len - sent, 0);
			if (send_res <= 0)
				error("Server was disconnected");
			sent += send_res;
		}
		free(msg_body);
		free(m->text);

		char ok[2];

		int read = 0;
		while (read < 2)
		{
			int recv_res = recv(sock, ok + read, 2, 0);
			if (recv_res < 0) error("Server was disconnected");
			read += recv_res;
		}

		if (ok[0] != 'o' || ok[1] != 'k')
			error("Something went wrong while recv.");
	}

	WSACleanup();
	closesocket(sock);
	free(queue.all_messages);

	return 0;
}