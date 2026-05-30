#include <sys/socket.h>
#include <netinet/in.h>
#include <assert.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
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


#define PLAINTEXT_RESPONSE "HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nContent-Length: 27\r\n\r\nHello, world!... I guess..."
int respond_with_404(int client_fd) {
    static char request[4096];
    int received = recv(client_fd, request, sizeof(request), 0);
    if (received <= 0) {
        if (received < 0 && errno != ECONNRESET)
            fatal_error("recv()");
        else
            return -1;
    }

    int sent = send(client_fd, PLAINTEXT_RESPONSE, strlen(PLAINTEXT_RESPONSE), 0);
    if (sent < 0)
        fatal_error("send()");
    return 1;
}

void handle_client_loop(int client_fd) {
    while (respond_with_404(client_fd) >= 0);
    close(client_fd);
}