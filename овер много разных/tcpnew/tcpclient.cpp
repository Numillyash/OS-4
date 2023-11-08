#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <unistd.h> 

const int message_body_max_size = 512*1024;
char *message_body;

int miss_limit = 100;

void send_bytes(int sock, const char* buff, int size)
{
    while (size > 0)
        {
            int sent = send(sock, buff, size, 0);
            //printf("%d\n", sent);
            if (sent > 0)
            {
                size -= sent;
                buff += sent;
            }

            if (sent == 0)
                miss_limit--;
            if (miss_limit == 0) exit(-1);
        }
}

void read_ok(int sock)
{
    int size = 2;
    char buff[2];
    while (size > 0)
    {
        int sent = recv(sock, buff, size, 0);
        
        if (sent > 0)
            size -= sent;
        if (sent == 0)
            miss_limit--;
        if (miss_limit == 0) exit(-1);
    }
}

bool send_message(int sock, FILE* ifstream)
{
	char h, m, s, hh, mm, ss;
	unsigned B;
    static int message_id = 0;

	int id = htonl(message_id);

	

	int correctly_read_params = fscanf(ifstream, "%hhd:%hhd:%hhd", &h, &m, &s);

	if (correctly_read_params != 3 || h > 23 || h < 0 || m > 59 || m < 0 || s > 59 || s < 0)
	{
        if(fgets(message_body, message_body_max_size, ifstream)) return true;
        return false;
    }

	correctly_read_params = fscanf(ifstream, "%hhd:%hhd:%hhd", &hh, &mm, &ss);

    if (correctly_read_params != 3 || h > 23 || h < 0 || m > 59 || m < 0 || s > 59 || s < 0)
	{
        if(fgets(message_body, message_body_max_size, ifstream)) return true;
        return false;
    }

    send_bytes(sock, (char*)&id, 4);
	send_bytes(sock, &h, 1);
	send_bytes(sock, &m, 1);
	send_bytes(sock, &s, 1);
	send_bytes(sock, &hh, 1);
	send_bytes(sock, &mm, 1);
	send_bytes(sock, &ss, 1);

	fscanf(ifstream, "%u ", &B);

	B = htonl(B);

    send_bytes(sock, (char*)&B, 4);

    memset(message_body, 0, message_body_max_size);
	char *message = fgets(message_body, message_body_max_size, ifstream);

    char *enter = strchr(message, '\n');
	if (enter) *enter = '\0';

	int size = strlen(message) + 1;

    send_bytes(sock, message_body, size);
    read_ok(sock);

	return true;
}

int main(int argc, char* argv[])
{
	message_body = (char*)calloc(65537, 1);

	char* port_str = strchr(argv[1], ':');
	*port_str++ = '\0';
	short port = atoi(port_str);

	int sock = socket(AF_INET, SOCK_STREAM, 0);
	sockaddr_in addr;
	addr.sin_addr.s_addr = inet_addr(argv[1]);
	addr.sin_family = AF_INET;
	addr.sin_port = htons(port);

    if (connect(sock, (sockaddr*)&addr, sizeof(addr)))
        return -1;

	int rcvtimeo = 100;
	setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (char*)&rcvtimeo, sizeof(int));

    message_body = (char*) malloc(message_body_max_size);

    send_bytes(sock, "put", 3);

    FILE* input = fopen(argv[2], "r");
    while (send_message(sock, input));
    fclose(input);

}
