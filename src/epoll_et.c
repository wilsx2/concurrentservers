#include "shared.h"
#include <sys/epoll.h>
#include <unistd.h>
#include <stdint.h>

#define MAX_EVENTS UINT16_MAX

void accept_incoming_connections(int epfd, int listener_fd) {
    // Accept connections until accepting more would cause a blocking event on our nonblocking socket
    int new_fd;
    while ((new_fd = accept(listener_fd, NULL, NULL)) > -1) {
        set_nonblocking(new_fd);
        
        // Add to epoll
        struct epoll_event ev;
        ev.data.fd = new_fd;
        ev.events = EPOLLIN | EPOLLOUT | EPOLLHUP | EPOLLET;
        int res = epoll_ctl(epfd, EPOLL_CTL_ADD, new_fd, &ev);
        if (res < 0)
            fatal_error("epoll_ctl()");
    }
    if (errno != EWOULDBLOCK && errno != EAGAIN)
        fatal_error("accept()");
}

void close_connection(int epfd, int conn_fd) {
    close(conn_fd);
    epoll_ctl(epfd, EPOLL_CTL_DEL, conn_fd, NULL);
}

int main() {
    char buffer[4096];

    // Create epoll instance
    struct epoll_event events[MAX_EVENTS];
    int epfd = epoll_create1(0);
    if (epfd < 0)
        fatal_error("epoll_create1()");

    // Create and add socket listener
    int listener_fd = create_listener();
    set_nonblocking(listener_fd);

    struct epoll_event ev;
    ev.data.fd = listener_fd;
    ev.events = EPOLLIN | EPOLLET;
    int res = epoll_ctl(epfd, EPOLL_CTL_ADD, listener_fd, &ev);
    if (res < 0)
        fatal_error("epoll_ctl()");

    // Handle incoming connections
    while (1) {
        int count = epoll_wait(epfd, events, MAX_EVENTS, -1);
        if (count < 0)
            fatal_error("epoll_wait()");

        for (int i = 0; i < count; ++i) {
            if (events[i].data.fd == listener_fd) {
                accept_incoming_connections(epfd, listener_fd);
            } else {
                // Handle event on client connection
                if ((events[i].events & EPOLLERR) | (events[i].events & EPOLLHUP)) {
                    close_connection(epfd, events[i].data.fd);
                    continue;
                }
                if (events[i].events & EPOLLIN) {
                    int received;
                    while ((received = recv(events[i].data.fd, buffer, sizeof(buffer), 0)) > 0);

                    if (received < 0 && errno != ECONNRESET) {
                        if (errno != EWOULDBLOCK && errno != EAGAIN)
                            fatal_error("recv()");
                    } else {
                        close_connection(epfd, events[i].data.fd);
                        continue;
                    }
                }
                if (events[i].events & EPOLLOUT) {
                    int sent;
                    while ((sent = send(events[i].data.fd, PLAINTEXT_RESPONSE, strlen(PLAINTEXT_RESPONSE), 0)) > 0);
                    if (sent < 0 && errno != ECONNRESET) {
                        if (errno != EWOULDBLOCK && errno != EAGAIN)
                            fatal_error("send()");
                    } else
                        close_connection(epfd, events[i].data.fd);
                }
            }
        }
    } 

    return 0;
}