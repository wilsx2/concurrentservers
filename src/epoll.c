#include "shared.h"
#include <sys/epoll.h>
#include <unistd.h>
#include <stdint.h>

#define MAX_EVENTS UINT16_MAX

void accept_connection(int epfd, int listener_fd) {
    // Accept connection from listener
    int new_fd = accept(listener_fd, NULL, NULL);
    if (new_fd < 0)
        fatal_error("accept()");
    
    // Add to epoll
    struct epoll_event ev;
    ev.data.fd = new_fd;
    ev.events = EPOLLIN | EPOLLOUT | EPOLLHUP;
    int res = epoll_ctl(epfd, EPOLL_CTL_ADD, new_fd, &ev);
    if (res < 0)
        fatal_error("epoll_ctl()");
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
    struct epoll_event ev;
    ev.data.fd = listener_fd;
    ev.events = EPOLLIN;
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
                accept_connection(epfd, listener_fd);
            } else {
                // Handle event on client connection
                if ((events[i].events & EPOLLERR) | (events[i].events & EPOLLHUP)) {
                    close_connection(epfd, events[i].data.fd);
                    continue;
                }
                if (events[i].events & EPOLLIN) {
                    int received = recv(events[i].data.fd, buffer, sizeof(buffer), 0);

                    if (received <= 0) {
                        if (received < 0 && errno != ECONNRESET)
                            fatal_error("recv()");
                        else {
                            close_connection(epfd, events[i].data.fd);
                            continue;
                        }
                    }
                }
                if (events[i].events & EPOLLOUT) {
                    int sent = send(events[i].data.fd, PLAINTEXT_RESPONSE, strlen(PLAINTEXT_RESPONSE), 0);
                    if (sent < 0 && errno != ECONNRESET)
                        fatal_error("send()");
                    else
                        close_connection(epfd, events[i].data.fd);
                }
            }
        }
    } 

    return 0;
}