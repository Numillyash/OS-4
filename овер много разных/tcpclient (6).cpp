#include <sys/socket.h>
#include <unistd.h> // close
#include <fcntl.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#pragma pack(push, 1)
typedef struct
{
	int id;
	char day;
	char month;
	unsigned short year;
	short A;
	unsigned int B;
} MessageHead;
#pragma pack(pop)

typedef struct
{
	MessageHead head;
	char* text;
	int textLen;
} Message;


Message* message = NULL;
int messageSize = sizeof(MessageHead) + 4;
int messageCount = 0;

char* readMessage(FILE* file)
{
	char c = fgetc(file);
	if (c == EOF) return NULL;

	int textSize = 0;
	int textBufferSize = 256;
	char* text = (char*)calloc(textBufferSize, sizeof(char));

	if (text == NULL)
		exit(-1);

	do {
		if (c == EOF || c == '\n')
		{
			if (c == '\n' && textSize == 0)
			{
				c = fgetc(file);
				continue;
			}
			return text;
		}
		else
		{
			text[textSize++] = c;
			if (textSize >= textBufferSize)
			{
				textBufferSize += 256;
				char* newTextPtr = (char*)realloc(text, textBufferSize);
				if (newTextPtr == NULL)
					exit(-2);
				text = newTextPtr;
			}
		}

		c = fgetc(file);

	} while (1);
}

int check(char* str)
{
	int day, month, year, A, B;
	char phone[128];

	sscanf(str, "%d.%d.%d %d %d", &day, &month, &year, &A, &B);
	if (day < 0 || day > 31) return 0;
	if (month < 0 || month > 12) return 0;
	if (year < 0 || year > 65536) return 0;
	if (A > 32767 || A < -32768) return 0;
	if (B < 0 || B > 4294967295) return 0;

	return 1;
}

void readMessages(FILE* file)
{
	message = (Message*)calloc(messageSize, sizeof(Message));
	if (!message) exit(-3);

	int id = 0;
	while (1)
	{
		char *line = readMessage(file);

		if (line == NULL) break;
		if (check(line) == 0) continue;

		Message* msg = &message[messageCount++];
		sscanf(line, "%hhd.%hhd.%hu %hd %d ", &msg->head.day, &msg->head.month, &msg->head.year,
										  &msg->head.A, &msg->head.B);
		msg->head.id = htonl(id++);
		msg->head.A = htons(msg->head.A);
		msg->head.B = htonl(msg->head.B);
		msg->head.year = htons(msg->head.year);

		char *ptr_line = line;
		short space = 0;
		short space_index = 0;
		while(space != 3){
			if(ptr_line[space_index++] == ' '){
				space++;
			}
		}
		ptr_line = line + space_index;

		int len;
		char *msgText = (char*)calloc(255, sizeof(char));

		for(len=0; ptr_line[len] != '\0'; ++len){
			msgText[len] = ptr_line[len];
		}
		msgText[++len] = '\0';

		msg->textLen = len;
		msg->text = (char*)calloc(msg->textLen, sizeof(char));
		strcpy(msg->text, msgText);

		free(msgText);
		free(line);

		if (messageCount >= messageSize)
		{
			messageSize += sizeof(MessageHead) + 4;
			message = (Message*)realloc(message, messageSize * sizeof(Message));
		}
	}
}

void longSend(int sock, char *buff, int buffSize)
{
    int sendTotal = 0;
    int miss = 0;
    while (sendTotal < buffSize)
    {
        int sent = send(sock, buff + sendTotal, buffSize - sendTotal, 0);
        if (sent > 0)
            sendTotal += sent;
        else
        {
            if (miss++ > 100)
            {
                printf("Server was disconnected\n");
                exit(-8);
            }
            usleep(10 * 1000);
        }
    }
}

void readOk(int sock)
{
    char ok[3];
    int recivedTotal = 0;
    int miss = 0;
    while (recivedTotal < 2)
    {
        int recived = recv(sock, ok + recivedTotal, 2 - recivedTotal, 0);
        if (recived > 0)
            recivedTotal += recived;
        else
        {
            if (miss++ > 100)
            {
                printf("Server was disconnected\n");
                exit(-9);
            }
            usleep(10 * 1000);
        }
    }
}

struct {
	union
	{
		unsigned ip;
		unsigned char byte[4];
	};
} ip;

int main(int argc, char *argv[])
{
	if (argc != 3) exit(-4);

	short port;

	sscanf(argv[1], "%hhd.%hhd.%hhd.%hhd:%hd", ip.byte, ip.byte + 1, ip.byte + 2, ip.byte + 3, &port);

	int sock = socket(AF_INET, SOCK_STREAM, 0);
    printf("Socket created\n");

	sockaddr_in addr;
	addr.sin_port = htons(port);
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = ip.ip;

    printf("Addr init\n");

    for (int i = 0; i < 10; i++)
	{
        printf("Try %d\n", i);
        int code = connect(sock, (struct sockaddr*)&addr, sizeof(addr));
        if (code == 0) break;
        else if (i == 9)
        {
            printf("Server not found\n");
            exit(-999);
        }
        usleep(100 * 1000);
    }
    printf("Connected\n");

	FILE* file = fopen(argv[2], "r");
	readMessages(file);
	fclose(file);

    printf("File consist of %d messages\n", messageCount);

    longSend(sock, "put", 3);

    for (int i = 0; i < messageCount; i++)
    {
        printf("%d\n", i);
        int dataSize = sizeof(MessageHead) + message[i].textLen;
        char* sendBuffer = (char*)calloc(dataSize, sizeof(char));

        if (sendBuffer == NULL) exit(-5);

        memcpy(sendBuffer, &message[i].head, sizeof(MessageHead));
        memcpy(sendBuffer + sizeof(MessageHead), message[i].text, message[i].textLen);

        longSend(sock, sendBuffer, dataSize);
        
        free(sendBuffer);

        readOk(sock);
    }

	close(sock);
	return 0;
}
