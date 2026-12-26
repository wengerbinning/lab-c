#include <stdio.h>
#include <unistd.h>

#include <sys/socket.h>
#include <arpa/inet.h>

#define PORT 7000

int main (int argc, char *argv[]) {
	int fd, cli;
	char buffer[1024 + 1];
	struct sockaddr_in sa = { 0 };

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

	if ((cli = accept(fd, NULL, NULL)) < 0) {
		perror("accept error");
		close(fd);
		return -1;
	}

	size_t n = read(cli, buffer, sizeof(buffer));
	if (0 < n)
		write(cli, buffer, n);

	close(cli);
	close(fd);

	return 0;
}
