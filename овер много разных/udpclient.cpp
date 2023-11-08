#ifdef _WIN32
#define _CRT_SECURE_NO_WARNINGS
#define _WINSOCK_DEPRECATED_NO_WARNINGS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winsock2.h>
// Директива линковщику: использовать библиотеку сокетов 
#pragma comment(lib, "ws2_32.lib") 
#else // LINUX
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/select.h>
#include <netdb.h>
#include <errno.h>
#endif
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

int receivedMessages[20] = { 0 };
int messageCounter = 0, sendedmesageCounter = 0, receivedmessageCounter = 0;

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

// Функция принимает дейтаграмму от удаленной стороны. 
// Возвращает 0, если в течение 100 миллисекунд не было получено ни одной дейтаграммы
unsigned int recv_response(int s) {
	char datagram[1024];
	struct timeval tv = { 0, 100 * 1000 }; // 100 msec
	int res;
	fd_set fds;
	FD_ZERO(&fds); FD_SET(s, &fds);
	// Проверка - если в сокете входящие дейтаграммы 
	// (ожидание в течение tv)
	res = select(s + 1, &fds, 0, 0, &tv);
	if (res > 0){
		// Данные есть, считывание их
		struct sockaddr_in addr;
		int addrlen = sizeof(addr);
		int received = recvfrom(s, datagram, sizeof(datagram), 0, (struct sockaddr*) & addr, &addrlen);
		if (received <= 0){
			// Ошибка считывания полученной дейтаграммы 
			sock_err("recvfrom", s);
			return 0;
		}
		else{ //Возможно исправить
			int i = 0;
			while( i < received){
				long messageNum = htonl(*(long*)(datagram + i));
				if (!receivedMessages[messageNum]){
					receivedMessages[messageNum] = 1;
					receivedmessageCounter++;
				}
				i += 4;
			}
		}
	}
	else if (res == 0) return 0; // Данных в сокете нет, возврат ошибки
	else{
		sock_err("select", s);
		return 0;
	}
}

void sending(FILE* f, int s, struct sockaddr_in* addr) {
	sendedmesageCounter = 0;
	int msgCount = 0;
	for (; !feof(f);) {
		char str[300000] = { 0 }, finalMessage[300000], *data;
		unsigned int l = 0, AA;
		int BBB, hh, mm, ss;
		if (fgets(str, 300000, f) == NULL) break;
		size_t bfSize = strlen(str);

		if (*str == '\n') continue;
		if (receivedMessages[msgCount]) continue;
		
		int messagePart = htonl(msgCount);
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

		if(feof(f)) l = strlen(data);
		else l = strlen(data) - 1;
		messagePart = htonl(l);
		memcpy(finalMessage + 13, &messagePart, 4);
		memcpy(finalMessage + 17, data, l);

		int result = sendto(s, finalMessage, l + 17, 0, (struct sockaddr*) addr, sizeof(struct sockaddr_in));
		if (result <= 0) sock_err("sendto", s);
		sendedmesageCounter++;
		msgCount++;
	}
	messageCounter = msgCount;
}

int main(int argc, char* argv[]){
	int s;
	struct sockaddr_in addr;
	int i = 1;
	// Инициалиазация сетевой библиотеки
	init();

	// Создание UDP-сокета
	s = socket(AF_INET, SOCK_DGRAM, 0);
	if (s < 0) return sock_err("socket", s);

	// Заполнение структуры с адресом удаленного узла
	memset(&addr, 0, sizeof(addr));
	char IP4[32] = { 0 };
	strcpy(IP4, argv[1]);
	char* address = IP4;
	char* port = IP4;
	while (*port != ':') port++;
	*port = '\0';
	port++;
	addr.sin_family = AF_INET;
	addr.sin_port = htons(atoi(port));
	addr.sin_addr.s_addr = inet_addr(address);

	// Выполняется 5 попыток отправки и затем получения дейтаграммы.
	// Если запрос или ответ будет потерян - данные будут запрошены повторно
	for(;;){
		printf(" sending request: attempt %d\n", i);
		// Отправка запроса на удаленный сервер
		FILE* f = fopen(argv[2], "r");
		sending(f, s, &addr);

		// Попытка получить ответ. Если ответ получен - завершение цикла попыток
		int j = 0;
		while (j < ((messageCounter < 20) ? messageCounter : 20)) {
			if (recv_response(s) == 1) return -1;
			j++;
		}
		if (messageCounter == receivedmessageCounter || receivedmessageCounter >= 20) break;

		i += 1;
	}
	// Закрытие сокета
	s_close(s);
	deinit();
	return 0;
}