#define _CRT_SECURE_NO_WARNINGS
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winsock2.h>
// Директива линковщику: использовать библиотеку сокетов
#pragma comment(lib, "ws2_32.lib")
#else // LINUX
#include <sys/types.h>
#include <sys/socket.h>	
#include <netdb.h>
#include <errno.h>
#include <sys/poll.h>
#include <fcntl.h>
#endif
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#define CC 200
int trigger = 0;

int set_non_block_mode(int s){
#ifdef _WIN32
	unsigned long mode = 1;
	return ioctlsocket(s, FIONBIO, &mode);
#else
	int fl = fcntl(s, F_GETFL, 0);
	return fcntl(s, F_SETFL, fl | O_NONBLOCK);
#endif
}

int init(){
#ifdef _WIN32
	// Для Windows следует вызвать WSAStartup перед началом использования сокетов
	WSADATA wsa_data;
	return (0 == WSAStartup(MAKEWORD(2, 2), &wsa_data));
#else
	return 1; // Для других ОС действий не требуется
#endif
}

void deinit(){
#ifdef _WIN32
	// Для Windows следует вызвать WSACleanup в конце работы
	WSACleanup();
#else
	// Для других ОС действий не требуется
#endif
}

int sock_err(const char* function, int s){
	int err;
#ifdef _WIN32
	err = WSAGetLastError();
#else
	err = errno;
#endif
	fprintf(stderr, "%s: socket error: %d\n", function, err);
	return -1;
}

void s_close(int s){
#ifdef _WIN32
	closesocket(s);
#else
	close(s);
#endif
}

void receiving(FILE* f, struct sockaddr_in* addr, int s) { 
	unsigned int ip = ntohl(addr->sin_addr.s_addr), port = ntohs(addr->sin_port), AA;
	int BBB, hh, mm, ss, messageLength;

	char buffer[1000] = { '\0' };
	int response = recv(s, buffer, 17, 0);
	if (response <= '\0') return;
	
	AA = ntohs(*(short*)(buffer + 4));
	BBB = ntohl(*(unsigned long*)(buffer + 6));
	hh = *(char*)(buffer + 10);
	mm = *(char*)(buffer + 11);
	ss = *(char*)(buffer + 12);
	messageLength = ntohl(*(unsigned long*)(buffer + 13));

	char* finalMessage = (char*)malloc((messageLength + 1) * sizeof(char));
	finalMessage[messageLength] = '\0';
	recv(s, finalMessage, messageLength, 0);

	fprintf(f, "%u.%u.%u.%u:%d %d %d %d%d:%d%d:%d%d %s\n", (ip >> 24) & 0xFF, (ip >> 16) & 0xFF, (ip >> 8) & 0xFF, (ip) & 0xFF, port, 
		    AA, BBB, hh / 10, hh % 10, mm / 10, mm % 10, ss / 10, ss % 10, finalMessage);

	for (int i = 0; i < messageLength; i++) {
		if (!strncmp(finalMessage + i, "stop\0", 5) || !strncmp(finalMessage + i, "stop\n", 5)) {
			trigger = 1;
			break;
		}
	}
	char vibecheck[3] = "ok";
	send(s, vibecheck, 2, 0);
}

int main(int argc, char* argv[]) {
	FILE* f = fopen("msg.txt", "a+");
	unsigned long counter = 0;
	int controlArray[CC] = { 0 };

	int ls; // Сокет, прослушивающий соединения
	struct sockaddr_in addr;
	init(); // Инициалиазация сетевой библиотеки
	ls = socket(AF_INET, SOCK_STREAM, 0); // Создание TCP-сокета
	if (ls < 0) return sock_err("socket", ls);
	set_non_block_mode(ls); // Неблокирующий режим

	// Заполнение адреса прослушивания
	memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_port = htons(atoi(argv[1])); // Прослушиваемый порт
	addr.sin_addr.s_addr = htonl(INADDR_ANY); // Любой адрес

	if (bind(ls, (struct sockaddr*) & addr, sizeof(addr)) < 0) return sock_err("bind", ls); // Связь адреса и сокета, чтобы он мог принимать входящие дейтаграммы 
	if (listen(ls, 1) < 0) return sock_err("listen", ls); // Начало прослушивания

	printf("Listening port: %s\n", argv[1]);

	int cs[CC]; // Сокеты с подключенными клиентами
	struct pollfd pfd[CC + 1];
	int i;

	// В отличие от select, массив pfd не обязательно заполнять перед каждым вызовом poll
	for (i = 0; i < CC; i++){
		pfd[i].fd = cs[i];
		pfd[i].events = POLLIN | POLLOUT;
	}
	pfd[CC].fd = ls;
	pfd[CC].events = POLLIN;

	while (1){ // Ожидание событий в течение 1 сек
		char testMSG[4];
#ifdef _WIN32
		int ev_cnt = WSAPoll(pfd, sizeof(pfd) / sizeof(pfd[0]), 1000);
#else
		int ev_cnt = poll(pfd, sizeof(pfd) / sizeof(pfd[0]), 1000)
#endif
			if (ev_cnt > 0){
				for (i = 0; i < CC; i++){
					if ((pfd[i].revents & POLLHUP) || (pfd[i].revents & POLLERR)){ // Сокет cs[i] - клиент отключился/возникла ошибка. Можно закрывать сокет
						s_close(cs[i]);
						*(controlArray + i) = 0;
					}
					if (pfd[i].revents & POLLIN){ // Сокет cs[i] доступен на чтение, можно вызывать recv/recvfrom
						if (*(controlArray + i) == 0) {
							recv(cs[i], testMSG, 3, 0);
							if (!strcmp(testMSG, "put")) controlArray[i] = 1;
						}
						if (*(controlArray + i) == 1) receiving(f, &addr, cs[i]);
						if (trigger == 1){
							puts("'stop' message arrived\n");
							for (int l = 0; l < counter; l++) s_close(cs[i]);
							s_close(ls);
							fclose(f);
							deinit();
							return 0;
						}
					}
					if (pfd[i].revents & POLLOUT){ // Сокет cs[i] доступен на запись, можно вызывать send/sendto
						//Не обрабатывается 
					}
				}
				if (pfd[CC].revents & POLLIN){ // Сокет ls доступен на чтение - можно вызывать accept, принимать новое подключение. Новый сокет следует добавить в cs и создать для него структуру в pfd.
					int addrLength = sizeof(addr);
					int sNew = accept(ls, (struct sockaddr*) & addr, &addrLength);
					set_non_block_mode(sNew);
					if (sNew < 0) {
						sock_err("accept", sNew);
						return 0;
					}
					cs[counter] = sNew;
					pfd[counter].fd = sNew;
					++counter;
					unsigned int ip = ntohl(addr.sin_addr.s_addr);
					printf("Connected: %u.%u.%u.%u\n", (ip >> 24) & 0xFF, (ip >> 16) & 0xFF, (ip >> 8) & 0xFF, (ip) & 0xFF);
				}
			}
			else{
				// Тайтмаут или ошибка
			}
	}
	s_close(ls);
	deinit();
	return 0;
}