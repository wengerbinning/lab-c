#include <stdio.h>
#include <unistd.h>

#include <sys/socket.h>
#include <arpa/inet.h>


#define PORT 7000


int running = 1;

int main (int argc, char *argv[]) {
	int fd;
	char buffer[1024 + 1];
	struct sockaddr_in sa = { 0 };

	// setvbuf(stdout, NULL, _IONBF, 0);

	if ((fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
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

	if (listen(fd, 0) < 0) {
		perror("listen socket error");
		close(fd);
		return -1;
	}

	while (running) {
		int cli;
		struct sockaddr_in cadr = { 0 };
		socklen_t clen = sizeof(cadr);
		char *addr;
		size_t n;

		if ((cli = accept(fd, (struct sockaddr *)&cadr, &clen)) < 0) {
			perror("accept error");
			running = 0;
			continue;
		}

		addr = buffer;
		if (inet_ntop(AF_INET, &cadr.sin_addr, addr, INET_ADDRSTRLEN))
			printf("[%s:%u] ", addr, ntohs(cadr.sin_port));
		fflush(stdout);

		while (0 <= (n = recv(cli, buffer, sizeof(buffer), 0))) {
			if (n == 0)
				break;

			buffer[n] = '\0';
			printf("%s", buffer);
			if (0 < n)
				write(cli, buffer, n);
		}
		printf(" |\n");

		close(cli);
	}

	close(fd);

	return 0;
}
