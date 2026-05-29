#include "shared.h"
#include <poll.h>
#include <unistd.h>
#include <stdint.h>

#define MAXIMUM_SOCKETS UINT16_MAX

void connection_add(struct pollfd fds[], size_t *last_i, int new_fd) {
    ++(*last_i);
    fds[*last_i].fd = new_fd;
    fds[*last_i].events = POLLIN | POLLOUT | POLLHUP;
}

void connection_erase(struct pollfd fds[], size_t *last_i, size_t i) {
    close(fds[i].fd);
    fds[i] = fds[*last_i];
    --(*last_i);
}

int main() {
    struct pollfd fds[MAXIMUM_SOCKETS];
    char buffer[4096];
    size_t connections = 0;

    // Create socket listener
    fds[0].fd = create_listener();
    fds[0].events = POLLIN;

    // Handle incoming connections
    while (1) {
        int ret = poll(fds, MAXIMUM_SOCKETS, -1);
        if (ret < 0)
            fatal_error("poll()");

        // Accept connections from listener
        if (fds[0].revents & POLLIN) {
            int new_fd = accept(fds[0].fd, NULL, NULL);
            if (new_fd < 0)
                fatal_error("accept()");

            connection_add(fds, &connections, new_fd);
        }

        // Handle peer events
        for (size_t i = connections; i > 0; --i) { // Reverse iteration b/c we may delete elements
            if ((fds[i].revents & POLLERR) | (fds[i].revents & POLLHUP)) {
                connection_erase(fds, &connections, i); // Case and point
                continue;
            }

            if (fds[i].revents & POLLIN) {
                int received = recv(fds[i].fd, buffer, sizeof(buffer), 0);

                if (received <= 0) {
                    if (received < 0 && errno != ECONNRESET)
                        fatal_error("recv()");
                    else {
                        connection_erase(fds, &connections, i);
                        continue;
                    }
                }
            }
            if (fds[i].revents & POLLOUT) {
                int sent = send(fds[i].fd, PLAINTEXT_RESPONSE, strlen(PLAINTEXT_RESPONSE), 0);
                if (sent < 0 && errno != ECONNRESET)
                    fatal_error("send()");
            } 
        }
    } 

    return 0;
}