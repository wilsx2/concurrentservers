#include "shared.h"
#include <poll.h>
#include <unistd.h>
#include <stdint.h>

#define MAXIMUM_SOCKETS (1 << 12)

void connection_add(struct pollfd pfds[], struct connection conns[], size_t *last_i, int new_fd) {
    ++(*last_i);
    pfds[*last_i].fd = new_fd;
    pfds[*last_i].events = POLLIN | POLLOUT | POLLHUP;
    conns[*last_i] = connection_create(new_fd);
}

void connection_erase(struct pollfd pfds[], struct connection conns[], size_t *last_i, size_t i) {
    close(pfds[i].fd);
    pfds[i] = pfds[*last_i];
    conns[i] = conns[*last_i];
    --(*last_i);
}

int main() {
    struct pollfd pfds[MAXIMUM_SOCKETS];
    struct connection conns[MAXIMUM_SOCKETS];
    size_t connection_count = 0;

    // Create socket listener
    pfds[0].fd = create_listener();
    pfds[0].events = POLLIN;

    // Handle incoming connections
    while (1) {
        int ret = poll(pfds, MAXIMUM_SOCKETS, -1);
        if (ret < 0)
            fatal_error("poll()");

        // Accept connections from listener
        if (pfds[0].revents & POLLIN) {
            int new_fd = accept(pfds[0].fd, NULL, NULL);
            if (new_fd < 0)
                fatal_error("accept()");

            connection_add(pfds, conns, &connection_count, new_fd);
        }

        // Handle peer events
        for (size_t i = connection_count; i > 0; --i) { // Reverse iteration b/c we may delete elements
            if ((pfds[i].revents & POLLERR) | (pfds[i].revents & POLLHUP)) {
                connection_erase(pfds, conns, &connection_count, i); // Case and point
                continue;
            }

            if (pfds[i].revents & POLLIN) {
                int received = connection_recv(conns + i);
                if (received <= 0) {
                    if (received < 0 && errno != ECONNRESET)
                        fatal_error("recv()");
                    else {
                        connection_erase(pfds, conns, &connection_count, i);
                        continue;
                    }
                }
            }

            if (pfds[i].revents & POLLOUT) {
                int sent = connection_send(conns + i);
                if (sent < 0 && errno != ECONNRESET)
                    fatal_error("send()");
            }
        }
    } 

    return 0;
}