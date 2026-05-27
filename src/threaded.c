#include <sys/socket.h>
#include <sys/prctl.h>
#include <netinet/in.h>
#include <signal.h>
#include <unistd.h>
#include <stdlib.h>
#include <assert.h>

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

int create_acceptor() {
    int acceptor_fd = socket(AF_INET, SOCK_STREAM, 0);
    assert(acceptor_fd > -1);

    int enable = 1;
    int res = setsockopt(acceptor_fd, SOL_SOCKET, SO_REUSEADDR, &enable, sizeof(int));
    assert(res > -1);

    struct sockaddr_in acceptor_addr = {
        .sin_family = AF_INET,
        .sin_port = htons(5555),
        .sin_addr = {INADDR_ANY}
    };
    res = bind(acceptor_fd, (struct sockaddr*)&acceptor_addr, sizeof(acceptor_addr));
    assert(res > -1);
    res = listen(acceptor_fd, 128);
    assert(res > -1);

    return acceptor_fd;
}

int main() {
    int acceptor_fd = create_acceptor();

    while (1) {
        int client_fd = accept(acceptor_fd, NULL, NULL);
        
        pid_t pid = fork();
        if (pid == 0) {
            // I am child
            // When my parent dies, there is no point to continue on.
            prctl(PR_SET_PDEATHSIG, SIGKILL); 
            
            // I must serve my client 
            handle_client(client_fd);

            exit(EXIT_SUCCESS);
        }

        // I am parent. I must make more children to serve clients
    } 

    // Wait for a signal to stop execution.
    while(1);
    return 0;
}