#include <stdio.h>
#include <unistd.h>

#include <sys/socket.h>
#include <arpa/inet.h>

#define PORT 7000

int running = 1;

int main (int argc, char *argv[]) {
	int fd;
	char buffer[1024 + 1];
	char addr[INET_ADDRSTRLEN];
	struct sockaddr_in sa;
	struct sockaddr_in cadr = { 0 };
	socklen_t clen = sizeof(cadr);
	ssize_t n;



	if ((fd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
		perror("create socket error");
		return -1;
	}

	sa.sin_family = AF_INET;
	sa.sin_addr.s_addr = htonl(INADDR_ANY);
	sa.sin_port = htons(PORT);

	if (bind(fd, (struct sockaddr *)&sa, sizeof(sa)) < 0) {
		perror("bind socket error");
		close(fd);
		return -1;
	}

	while (0 < running) {
		if ((n = recvfrom(fd, buffer, (sizeof(buffer) - 1), 0, (struct sockaddr *)&cadr, &clen)) < 0) {
			perror("recvfrom error");
			running = 0;
			continue;
		}
		buffer[n] = 0x0;
		if (inet_ntop(AF_INET, &cadr.sin_addr, addr, INET_ADDRSTRLEN))
			printf("[%s:%u] ", addr, ntohs(cadr.sin_port));

		printf("%s\n", buffer);

		if (sendto(fd, buffer, n, 0, (struct sockaddr *)&cadr, clen) < 0) {
			perror("sendto error");
			running = 0;
			continue;
		}
	}

	close(fd);
	return 0;
}
