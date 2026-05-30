#include <sys/socket.h>
#include <netinet/in.h>
#include <assert.h>
#include <unistd.h>
#include <fcntl.h>
#define _GNU_SOURCE
#include <string.h>
#include <memory.h>
#include <stdlib.h>
#include <errno.h>
#include <stdio.h>
#include <stdint.h>

#define PORT 8080
#define BACKLOG_SIZE UINT16_MAX // Backlog should be greater than number of concurrent connections tested

void fatal_error(const char *msg) {
    perror(msg);
    exit(EXIT_FAILURE);
}

int create_listener() {
    int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    assert(listen_fd > -1);

    int enable = 1;
    int res = setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &enable, sizeof(int));
    if (res < 0)
        fatal_error("setsockopt(SO_REUSEADDR)");
    res = setsockopt(listen_fd, SOL_SOCKET, SO_REUSEPORT, &enable, sizeof(int)); // Thundering Herd
    if (res < 0)
        fatal_error("setsockopt(SO_REUSEPORT)");

    struct sockaddr_in listen_addr = {
        .sin_family = AF_INET,
        .sin_port = htons(PORT),
        .sin_addr = {INADDR_ANY}
    };
    res = bind(listen_fd, (struct sockaddr*)&listen_addr, sizeof(listen_addr));
    if (res < 0)
        fatal_error("bind()");
    res = listen(listen_fd, BACKLOG_SIZE);
    if (res < 0)
        fatal_error("listen()");

    return listen_fd;
}

void set_nonblocking(int sockfd) {
    int flags = fcntl(sockfd, F_GETFL, 0);
    fcntl(sockfd, F_SETFL, flags | O_NONBLOCK);
}

#define MINIMAL_RESPONSE "HTTP/1.1 200 OK\r\nContent-Length: 0\r\n\r\n"
#define MINIMAL_RESPONSE_LEN (sizeof(MINIMAL_RESPONSE) - 1)

const char *find_request_end(const char *data, size_t len) {
    const char *end = memmem(data, len, "\r\n\r\n", 4);
    return end ? end + 4 : NULL;
}

void handle_client_loop(int client_fd) {
    // NOTE: This assumes that all HTTP requests are get requests, and is not sensative to their content

    static const size_t BUFFER_SIZE = 1 << 12;
    char buf[BUFFER_SIZE];
    size_t filled = 0; // bytes currently in buf

    while (1) {
        // Append new data after whatever is already in the buffer
        ssize_t n = recv(client_fd, buf + filled, BUFFER_SIZE - filled, 0);
        if (n <= 0) // TODO: error check
            break;
        filled += (size_t)n;

        // Send one response per complete request found in the buffer
        const char *scan = buf;
        const char *end;
        while ((end = find_request_end(scan, (size_t)(buf + filled - scan))) != NULL) {
            if (send(client_fd, MINIMAL_RESPONSE, MINIMAL_RESPONSE_LEN, 0) < 0) // TODO: error check
                break;
            scan = end;
        }

        // Shift any partial request to the front of the buffer
        size_t leftover = (size_t)(buf + filled - scan);
        memmove(buf, scan, leftover);
        filled = leftover;
    }
    close(client_fd);
}

struct connection {
    int fd;
    char buf[1028];
    size_t filled;
    char responses_to_send;
    size_t bytes_to_send;
};

struct connection connection_create(int fd) {
    return (struct connection){
        .fd = fd,
        .filled = 0,
        .responses_to_send = 0,
        .bytes_to_send = 0
    };
}

int connection_recv(struct connection *conn) {
    // Append new data after whatever is already in the buffer
    int n = recv(conn->fd, conn->buf + conn->filled, sizeof(conn->buf) - conn->filled, 0);
    if (n < 0) {
        return -1;
    }
    conn->filled += (size_t)n;

    // Queue one response per complete request found in the buffer
    const char *scan = conn->buf;
    const char *end;
    while ((end = find_request_end(scan, (size_t)(conn->buf + conn->filled - scan))) != NULL) { // TODO: Check validity
        ++conn->responses_to_send;
        scan = end;
    }

    // Shift any partial request to the front of the buffer
    size_t leftover = (size_t)(conn->buf + conn->filled - scan);
    memmove(conn->buf, scan, leftover);
    conn->filled = leftover;

    return n;
}

int connection_send(struct connection *conn) {
    // 
    if (conn->bytes_to_send == 0) {
        if (conn->responses_to_send > 0) {
            conn->bytes_to_send = MINIMAL_RESPONSE_LEN;
            --conn->responses_to_send;
        } else {
            return 0;
        }
    }

    // Send from where we left off
    int n = send(conn->fd, MINIMAL_RESPONSE + MINIMAL_RESPONSE_LEN - conn->bytes_to_send, conn->bytes_to_send, 0);
    if (n < 0) {
        return n;
    }
    conn->bytes_to_send -= n;
    return n;
}