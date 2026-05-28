#include <sys/socket.h>
#include <netinet/in.h>
#include <assert.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <stdio.h>

#define PORT 8080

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
    res = listen(listen_fd, 65536); // Backlog should be greater than number of concurrent connections tested
    if (res < 0)
        fatal_error("listen()");

    return listen_fd;
}


const char *response = 
"HTTP/1.1 200 OK\r\n\
Content-Type: text/plain\r\n\
Content-Length: 27\r\n\
\r\n\
Hello, world!... I guess...";

void handle_client_loop(int client_fd) {
    char request[4096];
    while (1) {
        int received = recv(client_fd, request, sizeof(request), 0);
        if (received <= 0) {
            if (received < 0 && errno != ECONNRESET)
                fatal_error("recv()");
            else
                break;
        }

        int sent = send(client_fd, response, strlen(response), 0);
        if (sent < 0)
            fatal_error("send()");
    }
    close(client_fd);
}