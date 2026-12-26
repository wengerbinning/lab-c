#include <time.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

#include <sys/socket.h>
#include <arpa/inet.h>

#define PORT 7000

#define DESC "OPTIONS: \n"\
	"  -h, --help \n" \
	"  -V, --verion \n" \
	"  --send-delay <SEC> \n"


int main (int argc, char *argv[]) {
	int fd;
	const char *str;
	char buffer[1024 + 1];
	struct sockaddr_in sa = { 0 };

	int send_delay = 0;


	for (int i = 0; i < argc; i++) {
		if (i == 0)
			continue;

		if (0 == strcmp(argv[i], "-V")) {

		} else if (0 == strcmp(argv[i], "--send-delay")) {
			send_delay = atoi(argv[++i]);
		} else {
			printf("%s\n", argv[i]);
			printf("%s\n", DESC);
			if (0 == strcmp(argv[i], "-h"))
				return 0;
			return -1;
		}
	}


	if ((fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
		perror("create socket error");
		return -1;
	}

	sa.sin_family = AF_INET;
	sa.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	sa.sin_port = htons(PORT);

	if (connect(fd, (struct sockaddr *)&sa, sizeof(sa)) < 0) {
		perror("connect socket error");
		close(fd);
		return -1;
	}

	if (send_delay) {
		sleep(send_delay);
	}

	str = "Hello, World";
	if (send(fd, str, strlen(str), 0) < 0) {
		perror("send socket error");
		close(fd);
		return -1;
	}

	if (recv(fd, buffer, sizeof(buffer), 0) < 0) {
		perror("read socket error");
		close(fd);
		return -1;
	}

	printf("%s\n", buffer);
	close(fd);
	return 0;
}
