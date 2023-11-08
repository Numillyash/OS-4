#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winsock2.h>
#include <ws2tcpip.h>
// Директива линковщику: использовать библиотеку сокетов 
#pragma comment(lib, "ws2_32.lib") 
#else // LINUX
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <errno.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <netinet/in.h>
#include <arpa/inet.h>

int init() {
#ifdef _WIN32
	// Для Windows следует вызвать WSAStartup перед началом использования сокетов
	WSADATA wsa_data;
	return (0 == WSAStartup(MAKEWORD(2, 2), &wsa_data));
#else
	return 1; // Для других ОС действий не требуется
#endif
}

void deinit() {
#ifdef _WIN32
	// Для Windows следует вызвать WSACleanup в конце работы 
	WSACleanup();
#else
	//Для других ОС действий не требуется
#endif
}

int sock_err(const char* function, int s) {
	int err;
#ifdef _WIN32
	err = WSAGetLastError();
#else
	err = errno;
#endif
	fprintf(stderr, "%s: socket error: %d\n", function, err);
	return -1;
}

void s_close(int s) {
#ifdef _WIN32
	closesocket(s);
#else
	close(s);
#endif
}

/*
TCP сервер - OC Windows, poll
TCP клиент - OC Linux, g++ 5.x
TODO:
+7xxxxxxxxxx +7xxxxxxxxxx hh:mm:ss Message
где
+7xxxxxxxxxx - номер телефона, длина 12, x - цифра 0-9
hh:mm:ss - время, например: 23:14:51
Message - текст неограниченной длины, до конца строки.
Части записи отделяются друг от друга пробелом (одним).
*/

//Отправка сообщений вида AA BBB hh:mm:ss Message
int sending(int s, FILE* f) {
	int fileIndex = 0, messageCount = 0;
	for (; !feof(f);) {
		char arNum[4], arAA[2], arBBB[4], arHH[1], arMM[1], arSS[1], arLn[4];
		char finalMessage[300000];
		unsigned int AA, l = 0;
		int BBB, hh, mm, ss;
		size_t bSize = 0;
		char* str = (char*)calloc(1, sizeof(char)), * data;

		if (getline(&str, &bSize, f) == -1) continue;
		if (*str == '\n') continue;
			
		int messagePart = htonl(messageCount);
		memcpy(finalMessage, &messagePart, 4);
		data = strtok(str, " ");

		AA = atoi(data);
		messagePart = htons(AA);
		memcpy(finalMessage + 4, &messagePart, 2);
		data = strtok(NULL, " ");

		BBB = atoi(data);
		messagePart = htonl(BBB);
		memcpy(finalMessage + 6, &messagePart, 4);
		data = strtok(NULL, ":");

		hh = atoi(data);
		memcpy(finalMessage + 10, &hh, 1);
		data = strtok(NULL, ":");

		mm = atoi(data);
		memcpy(finalMessage + 11, &mm, 1);
		data = strtok(NULL, " ");

		ss = atoi(data);
		memcpy(finalMessage + 12, &ss, 1);
		data = strtok(NULL, "");

		if (feof(f)) l = strlen(data);
		else l = strlen(data) - 1;
		messagePart = htonl(l);
		memcpy(finalMessage + 13, &messagePart, 4);
		memcpy(finalMessage + 17, data, l);
		send(s, finalMessage, l + 17, MSG_NOSIGNAL);

		char correctCheck[3] = { '\0' };
		recv(s, &correctCheck, 2, MSG_NOSIGNAL);
		if (!strcmp(correctCheck, "ok")) fileIndex++;
		messageCount++;
	}
	if (fileIndex == messageCount) return 0;
	else return -1;
}

int main(int argc, char* argv[]) {
	//Инициализация переменных 
	int s;
	struct sockaddr_in addr;
	FILE* f = fopen(argv[2], "r");
	char controlMessage[4] = "put";

	// Инициалиазация сетевой библиотеки
	init();

	// Создание TCP-сокета
	s = socket(AF_INET, SOCK_STREAM, 0);
	if (s < 0) return sock_err("socket", s);

	// Заполнение структуры с адресом удаленного узла
	memset(&addr, 0, sizeof(addr));
	char IP4[32] = { 0 };
	strcpy(IP4, argv[1]);
	//char* address = strtok(IP4, ":");
	//char* port = strtok(NULL, "");
	char* address = IP4;
	char* port = IP4;
	while (*port != ':') port++;
	*port = '\0';
	port++;
	addr.sin_family = AF_INET;
	addr.sin_port = htons(atoi(port));
	inet_pton(AF_INET, address, &addr.sin_addr.s_addr);

	//192.168.0.112

	// Установка соединения, с ожиданием в размере 100 ms и последущая отправка на сервер в случае успешного установления соединения
	for (int waitIndex = 1; connect(s, (struct sockaddr*) & addr, sizeof(addr)) != 0 && waitIndex <= 10; waitIndex++) {
		if (waitIndex == 10) {
			s_close(s);
			deinit();
			return sock_err("connect", s);
		}
		usleep(100);
	}
	send(s, &controlMessage, 3, MSG_NOSIGNAL);
	if (sending(s, f) == -1) puts("sending error");

	// Закрытие соединения и файла
	fclose(f);
	s_close(s);
	deinit();
	return 0;
}