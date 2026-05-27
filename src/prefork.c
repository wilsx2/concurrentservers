#include <sys/socket.h>
#include <sys/prctl.h>
#include <sys/wait.h>
#include <netinet/in.h>
#include <signal.h>
#include <unistd.h>
#include <stdlib.h>
#include <assert.h>
#include <errno.h>

#define SIZE_OF_PROCESS_POOL 128

void handle_client(int client_fd) {
    char buff[4096];
    while (1) {
        int received = recv(client_fd, buff, sizeof(buff), 0);
        assert(received > -1);

        if (received > 0) {
            int sent = send(client_fd, buff, sizeof(buff), 0);
            assert(sent > -1);
        } else
            break;
    }
    close(client_fd);
}

void begin_accept_loop(int listen_fd) {
    while (1) {
        int client_fd = accept(listen_fd, NULL, NULL);
        assert(client_fd > -1);

        handle_client(client_fd);
    } 
}

int create_listener() {
    int listen_fd = socket(AF_INET, SOCK_STREAM, 0);

    int enable = 1;
    setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &enable, sizeof(int));
    setsockopt(listen_fd, SOL_SOCKET, SO_REUSEPORT, &enable, sizeof(int)); // Only wake up one process

    struct sockaddr_in listen_addr = {
        .sin_family = AF_INET,
        .sin_port = htons(5555),
        .sin_addr = {INADDR_ANY}
    };
    bind(listen_fd, (struct sockaddr*)&listen_addr, sizeof(listen_addr));
    listen(listen_fd, 128);

    return listen_fd;
}

int main() {
    int listen_fd = create_listener();

    for (int i = 0; i < SIZE_OF_PROCESS_POOL; ++i)
    {
        pid_t pid = fork();
        assert(pid > -1);


        if (pid == 0) {
            // I am child. 
            // I must die when my parent dies to prevent resource leakage
            prctl(PR_SET_PDEATHSIG, SIGHUP);
            // I must serve our clients
            begin_accept_loop(listen_fd);

            assert(0); // Unreachable
        }
        // I am parent. I must beget more children.
    }

    // I will continue to run until I am stopped.
    while(1);
    return 0;
}