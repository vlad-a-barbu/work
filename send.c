#include "vb.h"

#define MEM_SZ 		8 * 1024 * 1024
#define MEM_ALIGN 	8

int main(int argc, char *argv[]) {
	Mem mem;
	String8 filestr;
	int sock;
	int client;
	struct sockaddr addr;
	socklen_t addrlen;
	size_t total_sent;

	if (argc < 2) {
		printf("usage: %s [path]\n", argv[0]);
		return 1;
	}

	if (mem_init(&mem, MEM_SZ, MEM_ALIGN)) {
		LOG_ERROR("mem_init");
		return 1;
	}

	filestr = string8_from_file(argv[1], &mem);
	if (filestr.ptr == NULL) {
		LOG_ERROR("string8_from_file");
		return 1;
	}

	if (listen_tcp("3000", 1, &sock)) {
		LOG_ERROR("listen_tcp");
		return 1;
	}

	if ( (client = accept(sock, &addr, &addrlen)) == -1 ) {
		LOG_ERROR("accept");
		return 1;
	}

	total_sent = 0;
	while (1) {
		total_sent += send(client, filestr.ptr + total_sent, filestr.len - total_sent, 0);
		if (total_sent == filestr.len) {
			LOG_INFO("done");
			close(client);
			break;
		}
	}

	return 0;
}
