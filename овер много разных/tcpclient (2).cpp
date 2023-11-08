#define _CRT_SECURE_NO_WARNINGS
#define _WINSOCK_DEPRECATED_NO_WARNINGS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <stdio.h>
#include <stdlib.h>
#pragma comment(lib, "ws2_32.lib")

int servGetErrorMessage(const char*, const int); // Функция для вывода последнего сообщения об ошибке
void addGetLineFromFile(FILE*, char*); // Получение первых 35 байт из строки файла, до поля Message
int servSendMessageBase(int, char*, unsigned int); // Отправка 35 байт с предшествовавшим форматированием
int servSendMessageData(int, FILE*); // Отправка поля Message
int servReceiveMessage(const int); // Получение ответа от сервера - сообщения "ok"

struct sockaddr_in servInitSocketAddress(const char* argPort, const char* argIP)
{
	struct sockaddr_in servResultSocketAddress;
	memset(&servResultSocketAddress, 0, sizeof(servResultSocketAddress));
	servResultSocketAddress.sin_family = AF_INET;
	servResultSocketAddress.sin_port = htons(atoi(argPort));
	servResultSocketAddress.sin_addr.s_addr = inet_addr(argIP);
	return servResultSocketAddress;
}

int servGetErrorMessage(const char* servErrorName, const int servSocket)
{
	int servErrorCode = WSAGetLastError();
	fprintf(stderr, "%s: socket #%d error: %d\n", servErrorName, servSocket, servErrorCode);
	return -1;
}

void addGetLineFromFile(FILE* servSourceFile, char* servResultString)
{
	for (unsigned char i = 0; i < 35; i++)
	{
		int servInputSymbol = fgetc(servSourceFile);
		if (servInputSymbol == '\n' || servInputSymbol == EOF)
			break;
		servResultString[i] = (char)servInputSymbol;
	}
}

int servSendMessageBase(int servSocket, char* servMessageString, unsigned int servMessageNumber)
{
	int servResultCode = 0;
	union UNION { unsigned int Digit; char String[]; }servUnionMessageNumber;
	servUnionMessageNumber.Digit = servMessageNumber;
	if ((servResultCode = send(servSocket, servUnionMessageNumber.String, 4 * sizeof(char), 0)) < 0)
		return servGetErrorMessage("Send error", servSocket);
	if ((servResultCode = send(servSocket, servMessageString, 12 * sizeof(char), 0)) < 0)
		return servGetErrorMessage("Send error", servSocket);
	char* servMessageShift = strchr(servMessageString, ' ') + 1;
	if ((servResultCode = send(servSocket, servMessageShift, 12 * sizeof(char), 0)) < 0)
		return servGetErrorMessage("Send error", servSocket);
	servMessageShift = strchr(servMessageShift, ' ') + 1;
	char servMessageTime = (char)atoi(servMessageShift);
	if ((servResultCode = send(servSocket, &servMessageTime, sizeof(char), 0)) < 0)
		return servGetErrorMessage("Send error", servSocket);
	servMessageShift = strchr(servMessageShift, ':') + 1;
	servMessageTime = (char)atoi(servMessageShift);
	if ((servResultCode = send(servSocket, &servMessageTime, sizeof(char), 0)) < 0)
		return servGetErrorMessage("Send error", servSocket);
	servMessageShift = strchr(servMessageShift, ':') + 1;
	servMessageTime = (char)atoi(servMessageShift);
	if ((servResultCode = send(servSocket, &servMessageTime, sizeof(char), 0)) < 0)
		return servGetErrorMessage("Send error", servSocket);
	return 0;
}

int servSendMessageData(int servSocket, FILE* servSourceFile)
{
	for (int servResultCode = 0;;)
	{
		union UNION { int Digit; char String[]; }servUnionMessageNumber;
		servUnionMessageNumber.Digit = fgetc(servSourceFile);
		if (servUnionMessageNumber.Digit == '\n' || servUnionMessageNumber.Digit == EOF)
		{
			servUnionMessageNumber.Digit = 0;
			if ((servResultCode = send(servSocket, servUnionMessageNumber.String, sizeof(char), 0)) < 0)
				return servGetErrorMessage("Send error", servSocket);
			break;
		}
		if ((servResultCode = send(servSocket, servUnionMessageNumber.String, sizeof(char), 0)) < 0)
			return servGetErrorMessage("Send error", servSocket);
	}
	return 0;
}

int servReceiveMessage(const int servSocket)
{
	char servMessageBuffer[] = "\0\0\0";
	int servResultCode = recv(servSocket, servMessageBuffer, 2 * sizeof(char), 0);
	while (!servResultCode)
		servResultCode = recv(servSocket, servMessageBuffer, 2 * sizeof(char), 0);
	if (strncmp("ok", servMessageBuffer, 2) == 0)
		return 0;
	return (servResultCode = servGetErrorMessage("Reply \'ok\' is not received", servSocket));
}

int main(int argc, char** argv)
{
	char* argShift = strchr(argv[1], ':') + 1;
	char* argPort = (char*)calloc(6, sizeof(char));
	strncpy(argPort, argShift, strlen(argShift));
	char* argIP = (char*)calloc(16, sizeof(char));
	strncpy(argIP, argv[1], strlen(argv[1]) - (strlen(argShift) + 1));

	WSADATA servWsaData;
	WSAStartup(MAKEWORD(2, 2), &servWsaData);

	int servSocket = socket(AF_INET, SOCK_STREAM, 0);
	if (servSocket < 0)
		return servGetErrorMessage("Socket creation", servSocket);

	struct sockaddr_in servSocketAddress = servInitSocketAddress(argPort, argIP);

	free(argPort);
	free(argIP);

	int servResultCode = 0;

	for (unsigned char i = 0; i < 10; i++)
	{
		if ((servResultCode = connect(servSocket, (struct sockaddr*)&servSocketAddress, sizeof(servSocketAddress))) == 0)
			break;
		Sleep(100);
	}

	if (servResultCode != 0)
		return servGetErrorMessage("Connection timeout", servSocket);

	if ((servResultCode = send(servSocket, "\x70\x75\x74", 3, 0)) < 0)
		return servGetErrorMessage("Message \'put\' is not sent", servSocket);

	FILE* argFile = fopen(argv[2], "r");
	if (argFile == NULL)
		return servGetErrorMessage("File open error", servSocket);

	for (unsigned int i = 0;;)
	{
		if (feof(argFile))
			break;
		char servMessageStringBase[35];
		memset(servMessageStringBase, '\0', 35 * sizeof(char));
		addGetLineFromFile(argFile, servMessageStringBase);
		if (*servMessageStringBase == '\0')
			continue;
		servResultCode = servSendMessageBase(servSocket, servMessageStringBase, i);
		if (servResultCode)
			continue;
		servResultCode = servSendMessageData(servSocket, argFile);
		if (servResultCode)
			continue;
		servResultCode = servReceiveMessage(servSocket);
	}

	fclose(argFile);

	closesocket(servSocket);
	WSACleanup();
	return 0;
}