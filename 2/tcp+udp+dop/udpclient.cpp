#define WIN32_LEAN_AND_MEAN
#define _CRT_SECURE_NO_WARNINGS
#define _WINSOCK_DEPRECATED_NO_WARNINGS
#include <Windows.h>
#include <WinSock2.h>

#pragma comment(lib, "ws2_32.lib")

#include <string>
#include <iostream>
#include <stdlib.h>


int sent_messages = 0;
char* message_body;

int server_answer_cnt = 0;
int server_answer_ids[20];

char h, m, s;

bool send_message(SOCKET sock, sockaddr_in addr, FILE* ifstream)
{
	unsigned B;

	memset(message_body, 0, 65537);

	int id = htonl(sent_messages);

	memcpy(message_body, &id, 4);

	int correctly_read_params = fscanf(ifstream, "%hhd:%hhd:%hhd", &h, &m, &s);

	if (correctly_read_params != 3)
		return false;
	else
		sent_messages++;

	memcpy(message_body + 4, &h, 1);
	memcpy(message_body + 5, &m, 1);
	memcpy(message_body + 6, &s, 1);
	printf("%d:%d:%d\n", h, m, s);

	fscanf(ifstream, "%hhd:%hhd:%hhd", &h, &m, &s);

	memcpy(message_body + 7, &h, 1);
	memcpy(message_body + 8, &m, 1);
	memcpy(message_body + 9, &s, 1);
	printf("%d:%d:%d\n", h, m, s);

	fscanf(ifstream, "%u ", &B);

	B = htonl(B);

	memcpy(message_body + 10, &B, 4);

	char* message = fgets(message_body + 14, 65537 - 14, ifstream);

	char* enter = strchr(message, '\n');
	if (enter) *enter = 0;

	int size = strlen(message) + 14 + 1;

	for (int i = 0; i < server_answer_cnt; i++)
		if (server_answer_ids[i] == id)
			return true;

	sendto(sock, message_body, size, 0, (sockaddr*)&addr, sizeof(addr));

	return true;
}

int main(int argc, char* argv[])
{
	WSADATA unused;
	WSAStartup(MAKEWORD(2, 2), &unused);

	message_body = (char*)calloc(65537, 1);

	char* port_str = strchr(argv[1], ':');
	*port_str++ = '\0';
	short port = atoi(port_str);

	SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);
	sockaddr_in addr;
	addr.sin_addr.s_addr = inet_addr(argv[1]);
	addr.sin_family = AF_INET;
	addr.sin_port = htons(port);

	int rcvtimeo = 100;
	setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (char*)&rcvtimeo, sizeof(int));

	while (1)
	{
		sent_messages = 0;
		FILE* input = fopen(argv[2], "r");
		while (send_message(sock, addr, input));
		fclose(input);

		int sockaddr_len = sizeof(addr);
		int data_size = recvfrom(sock, (char*)server_answer_ids, 80, 0, (sockaddr*)&addr, &sockaddr_len);

		server_answer_cnt = data_size / 4;

		if (server_answer_cnt >= 20 || server_answer_cnt == sent_messages)
			break;
	}
}
