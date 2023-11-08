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
#include <fcntl.h>
#include <sys/time.h>
#include <sys/select.h>
#include <unistd.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#endif
#define connected 0
#define disconnected 1
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

struct timespec timing;
int startTime = 0;

unsigned long to_ms(struct timespec* tm) {
	return ((unsigned long)tm->tv_sec * 1000 + (unsigned long)tm->tv_nsec / 1000000);
}

int currentTime() {
	clock_gettime(CLOCK_REALTIME, &timing);
	return (((int)to_ms(&timing) - startTime) / 1000);
}

#define CC 200
int trigger = 0, clientsAdresses[CC] = { 0 }, clientsPorts[CC] = { 0 }, receivedmsgCount[CC] = { 0 }, msgArr[CC][CC];
int clientsTime[CC] = { 0 }, clientsStarttime[CC] = { 0 };
int msgCheck[CC] = { 0 };

int set_non_block_mode(int s) {
#ifdef _WIN32
	unsigned long mode = 1;
	return ioctlsocket(s, FIONBIO, &mode);
#else
	int fl = fcntl(s, F_GETFL, 0);
	return fcntl(s, F_SETFL, fl | O_NONBLOCK);
#endif
}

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
	// Для других ОС действий не требуется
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

void dataSending(int s, int clNumber, struct sockaddr_in* addr) {
	char* receivedmsgNum = (char*)calloc((*(receivedmsgCount + clNumber)) * 4, sizeof(char));
	int i = 0, j = 0;
	while (i < receivedmsgCount[clNumber]) {
		unsigned int number = htonl((unsigned int)msgArr[clNumber][i]);
		memcpy(&receivedmsgNum[j], &number, 4);
		i++;
		j += 4;
	}
	int sendRes = sendto(s, receivedmsgNum, (*(receivedmsgCount +clNumber)) * 4, MSG_NOSIGNAL, (struct sockaddr*) addr, sizeof(struct sockaddr_in));
	*(receivedmsgCount + clNumber) = 0;
	if (sendRes <= 0) sock_err("sendto", s);
	free(receivedmsgNum);
}

void dataP(int s, int clNumber, char* data, struct sockaddr_in* addr) { 
	unsigned int msgNum = ntohl(*(unsigned long*)data), AA;
	int BBB, i = 0;
	FILE* f = fopen("msg.txt", "a+");

	while (i < receivedmsgCount[clNumber]) {
		if (msgArr[clNumber][i] == msgNum) return;
		i++;
	}

	msgArr[clNumber][receivedmsgCount[clNumber]++] = msgNum;

	AA = ntohs(*(short*)(data + 4));
	BBB = ntohl(*(unsigned long*)(data + 6));
	int messageLength = ntohl(*(unsigned long*)(data + 13));
	char* msg = (char*)calloc(messageLength + 1, sizeof(char));
	strncpy(msg, (data + 17), messageLength * sizeof(char));

	fprintf(f, "%u.%u.%u.%u:%d %d %d %d%d:%d%d:%d%d %s\n\n", (clientsAdresses[clNumber] >> 24) & 0xFF, (clientsAdresses[clNumber] >> 16) & 0xFF,
		(clientsAdresses[clNumber] >> 8) & 0xFF, (clientsAdresses[clNumber]) & 0xFF, clientsPorts[clNumber], AA, BBB, data[10] / 10, data[10] % 10,
		data[11] / 10, data[11] % 10, data[12] / 10, data[12] % 10, msg);

	if (!strcmp(msg, "stop")) trigger = true;
	memset(data, '\0', 20 + messageLength);
	fclose(f);
	free(msg);
}

int main(int argc, char* argv[]) {
	init();
	int inputPorts = atoi(argv[2]) - atoi(argv[1]) + 1, *s = (int*)calloc(inputPorts, sizeof(int)), i = 0;
	struct sockaddr_in* addr = (struct sockaddr_in*)calloc(inputPorts, sizeof(struct sockaddr_in));
	while (i < inputPorts) {
		s[i] = socket(AF_INET, SOCK_DGRAM, 0);
		if (s[i] < 0) return sock_err("socket", s[i]);
		set_non_block_mode(s[i]);
		//Структура адреса прослушаемого узла
		memset(&addr[i], 0, sizeof(addr[i]));
		addr[i].sin_family = AF_INET;
		addr[i].sin_port = htons(atoi(argv[1]) + i);
		addr[i].sin_addr.s_addr = htonl(INADDR_ANY);
		if (bind(s[i], (struct sockaddr*)&addr[i], sizeof(addr[i])) < 0) return sock_err("bind", s[i]);
		i++;
	}

	fd_set rfd;
	fd_set wfd;
	int nfds = -1;
	struct timeval tv = { 1, 0 };
	int* cs = (int*)calloc(inputPorts, sizeof(int));

	while (1){
		FD_ZERO(&rfd);
		FD_ZERO(&wfd);
		for (i = 0; i < inputPorts; i++){
			FD_SET(*(s + i), &rfd);
			FD_SET(*(s + i), &wfd);
			if (nfds < *(s + i)) nfds = *(s + i);
		}
		if (select(nfds + 1, &rfd, &wfd, 0, &tv) > 0){
			int j = 0;
			while (j < inputPorts) {
				int receiving = 0;
				char data[64000] = { 0 };
				socklen_t addrlen = sizeof(addr[j]);
				if (FD_ISSET(*(s + j), &rfd)) {
					receiving = recvfrom(*(s + j), data, sizeof(data), 0, (struct sockaddr*) & addr[j], &addrlen);
					if (receiving > 0 && *(cs + j) == 0) {
						*(cs + j) = 1;
						*(clientsAdresses + j) = ntohl(addr[j].sin_addr.s_addr);;
						*(clientsPorts + j) = ntohs(addr[j].sin_port);
						*(clientsStarttime + j) = currentTime();
						msgCheck[j] = connected;
						printf("Detected new client: %u.%u.%u.%u:%d\n\n", 
							(*(clientsAdresses + j) >> 24) & 0xFF, (*(clientsAdresses + j) >> 16) & 0xFF, (*(clientsAdresses + j) >> 8) & 0xFF, (*(clientsAdresses + j)) & 0xFF, *(clientsPorts + j));
					}
					if (receiving > 0) {
						dataP(*(s + j), j, data, &addr[j]);
						msgCheck[j] = connected;
						printf("Datagram received from address: %u.%u.%u.%u:%d\n\n",
							(*(clientsAdresses + j) >> 24) & 0xFF, (*(clientsAdresses + j) >> 16) & 0xFF, (*(clientsAdresses + j) >> 8) & 0xFF, (*(clientsAdresses + j)) & 0xFF, *(clientsPorts + j));
					}
					else {
						sock_err("recvfrom", *(s + j));
						free(cs);
						free(s);
						free(addr);
						return 1;
					}
				}
				if (FD_ISSET(s[j], &wfd) && receiving){ // Сокет cs[i] доступен для записи. Функция send и sendto будет успешно завершена
					dataSending(*(s + j), j, &addr[j]);
					if (trigger == 1){
						int k = 0;
						while (k++ < inputPorts) {
							s_close(s[k]);
							msgCheck[k] = disconnected;
						}
						deinit();
						free(cs);
						free(s);
						free(addr);
						return 0;
					}
				}
				*(clientsTime + j) = currentTime() - *(clientsStarttime + j);
				if (*(clientsTime + j) >= 30 && msgCheck[j] == connected) { 
					cs[j] = 0;
					msgCheck[j] = disconnected;
					printf("Socket closed due to 30 seconds time\n\nInformation about %u.%u.%u.%u:%d cleared\n\n", 
						  (*(clientsAdresses + j) >> 24) & 0xFF, (*(clientsAdresses + j) >> 16) & 0xFF, (*(clientsAdresses + j) >> 8) & 0xFF, (*(clientsAdresses + j)) & 0xFF, *(clientsPorts + j));
				}
				j++;
			}
		}
		else { 
			// Произошел таймаут или ошибка
		}
	}
	free(cs);
	free(s);
	free(addr);
	return 0;
}