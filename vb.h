#ifndef VB_H
#define VB_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <assert.h>

/* BEGIN LOG */

static FILE *log_fd;

static FILE *get_log_fd(void) {
    return (log_fd != NULL) ? log_fd : stdout;
}

int log_to_file(const char *path) {
	FILE *fd;
	if ( (fd = fopen(path, "a")) == NULL ) {
		return 1;
	}
	log_fd = fd;
	return 0;
}

#define LOG(lvl, m1) 			fprintf(get_log_fd(), "[%s @ %s @ %d] %s | %s\n", lvl, __FILE__, __LINE__,  __func__, m1);
#define LOG2(lvl, m1, m2) 		fprintf(get_log_fd(), "[%s @ %s @ %d] %s | %s | %s\n", lvl, __FILE__, __LINE__, __func__, m1, m2);
#define LOG3(lvl, m1, m2, m3) 		fprintf(get_log_fd(), "[%s @ %s @ %d] %s | %s | %s | %s\n", lvl, __FILE__, __LINE__, __func__, m1, m2, m3);

#define LOG_DEBUG(m1) 			LOG("DEBUG", m1);
#define LOG_DEBUG2(m1, m2) 		LOG2("DEBUG", m1, m2);
#define LOG_DEBUG3(m1, m2, m3) 		LOG3("DEBUG", m1, m2, m3);

#define LOG_INFO(m1) 			LOG("INFO", m1);
#define LOG_INFO2(m1, m2) 		LOG2("INFO", m1, m2);
#define LOG_INFO3(m1, m2, m3) 		LOG3("INFO", m1, m2, m3);

#define LOG_WARNING(m1) 		LOG("WARNING", m1);
#define LOG_WARNING2(m1, m2)		LOG2("WARNING", m1, m2);
#define LOG_WARNING3(m1, m2, m3) 	LOG3("WARNING", m1, m2, m3);

#define LOG_ERROR(m1) 			LOG("ERROR", m1);
#define LOG_ERROR2(m1, m2) 		LOG2("ERROR", m1, m2);
#define LOG_ERROR3(m1, m2, m3) 		LOG3("ERROR", m1, m2, m3);

/* END LOG */

/* BEGIN MEM */

#define ALIGN_BY(sz, by) (((sz) + (by) - 1) / (by) * (by))

typedef struct {
	char   *ptr;
	size_t sz;
	size_t curr;
	size_t prev;
	size_t align;
} Mem;

int mem_init(Mem *mem, size_t sz, size_t align) {
	char *buff;
	Mem res;
	buff = (char *)calloc(sz, sizeof(char));
	if (buff == NULL) return 1;
	res.ptr = buff;
	res.sz = sz;
	res.curr = res.prev = 0;
	res.align = align;
	*mem = res;
	return 0;
}

Mem mem_from_buff(char *buff, size_t sz, size_t align) {
	Mem mem;
	memset(buff, 0, sz);
	mem.ptr = buff;
	mem.sz = sz;
	mem.curr = mem.prev = 0;
	mem.align = align;
	return mem;
}

void mem_deinit(Mem *mem) {
	free(mem->ptr);
	mem->ptr = NULL;
	mem->sz = 0;
	mem->curr = 0;
	mem->prev = 0;
	mem->align = 0;
}

void *mem_alloc(Mem *mem, size_t sz) {
	void *res;
	sz = ALIGN_BY(sz, mem->align);
	if (mem->curr + sz > mem->sz) return NULL;
	res = (void *)(mem->ptr + mem->curr);
	mem->curr += sz;
	return res;
}

Mem *mem_child(Mem *mem, size_t sz, size_t align) {
	Mem *child;
	child= (Mem *)mem_alloc(mem, sizeof(Mem) + sz);
	if (child == NULL) return NULL;
	child->ptr = (char *)child + sizeof(Mem);
	child->sz = sz;
	child->curr = 0;
	child->prev = 0;
	child->align = align;
	return child;
}

void mem_reset(Mem *mem) {
	mem->curr = 0;
	mem->prev = 0;
}

void mem_save_state(Mem *mem) {
	mem->prev = mem->curr;
}

void mem_restore_state(Mem *mem) {
	mem->curr = mem->prev;
}

uintptr_t mem_get_curr_ptr(Mem *mem) {
	return (uintptr_t)(mem->ptr + mem->curr);
}

/* END MEM */

/* BEGIN STRING */

typedef struct {
	char *ptr;
	size_t len;
} String8;

String8 string8_from_file(const char *path, Mem *mem) {
	String8 res;
	FILE *f;
	size_t sz, read_sz;
	char *buff;

	res.ptr = NULL;
	res.len = 0;

	f = fopen(path, "r");
	if (f == NULL) return res;
	fseek(f, 0, SEEK_END);
	sz = ftell(f);
	fseek(f, 0, SEEK_SET);
	mem_save_state(mem);
	buff = (char *)mem_alloc(mem, sz);
	if (buff == NULL) {
		fclose(f);
		return res;
	}
	read_sz = fread(buff, sizeof(char), sz, f);
	if (read_sz < sz) {
		mem_restore_state(mem);
		fclose(f);
		return res;
	}

	res.ptr = buff;
	res.len = sz;
	return res;
}

/* END STRING */

/* BEGIN SOCKET */

#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <unistd.h>

int listen_tcp(const char *port, int backlog, int *out_socket) {
	int fd, on;
	struct addrinfo *addr;
	struct addrinfo hints;

	fd = -1;
	addr = NULL;

	if ((fd = socket(PF_INET, SOCK_STREAM, 0)) == -1) {
		LOG_ERROR("socket");
		goto err;
	}

	on = 1;
	if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on)) == -1) {
		LOG_ERROR("setsockopt");
		goto err;
	}
	
	memset(&hints, 0, sizeof(hints));
	hints.ai_flags = AI_PASSIVE;
	hints.ai_family = PF_INET;
	hints.ai_socktype = SOCK_STREAM;
	if (getaddrinfo(NULL, port, &hints, &addr) != 0) {
		LOG_ERROR("getaddrinfo");
		goto err;
	}

	if (bind(fd, addr->ai_addr, addr->ai_addrlen) == -1) {
		LOG_ERROR("bind");
		goto err;
	}

	if (listen(fd, backlog) == -1) {
		LOG_ERROR("listen");
		goto err;
	}
	
	*out_socket = fd;
	freeaddrinfo(addr);
	return 0;

err:
	if (fd != -1) close(fd);
	if (addr) freeaddrinfo(addr);
	return 1;
}

int connect_tcp(const char *host, const char *port, int *out_socket) {
	int fd;
	struct addrinfo *addr;
	struct addrinfo hints;

	fd = -1;
	addr = NULL;

	if ((fd = socket(PF_INET, SOCK_STREAM, 0)) == -1) {
		LOG_ERROR("socket");
		goto err;
	}

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = PF_INET;
	hints.ai_socktype = SOCK_STREAM;
	if (getaddrinfo(host, port, &hints, &addr) != 0) {
		LOG_ERROR("getaddrinfo");
		goto err;
	}

	if (connect(fd, addr->ai_addr, addr->ai_addrlen) == -1) {
		LOG_ERROR("connect");
		goto err;
	}

	*out_socket = fd;	
	freeaddrinfo(addr);
	return 0;

err:
	if (fd != -1) close(fd);
	if (addr) freeaddrinfo(addr);
	return 1;

}

/* END SOCKET */

#endif
