#include "vb.h"

int main(int argc, char *argv[]) {
	int sock;
	char read_buff[0x100];
	size_t n;

	log_to_file("./send.log");

	if (argc < 3) {
		printf("usage: %s [host] [port]\n", argv[0]);
		return 1;
	}

	if (connect_tcp(argv[1], argv[2], &sock)) {
		LOG_ERROR("connect_tcp");
		return 1;
	}
	
	while (1) {
		n = recv(sock, read_buff, sizeof(read_buff) - 1, 0);
		if (n == 0) break;
		read_buff[n] = '\0';
		printf("%s", read_buff);
	}

	LOG_INFO("done");

	return 0;
}
