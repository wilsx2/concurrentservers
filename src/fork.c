#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <stdlib.h>

int main() {
    // Create socket listener
    int listen_fd = socket(AF_INET, SOCK_STREAM, 0);

    int enable = 1;
    setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &enable, sizeof(int));

    struct sockaddr_in listen_addr = {
        .sin_family = AF_INET,
        .sin_port = htons(5555),
        .sin_addr = {INADDR_ANY}
    };
    bind(listen_fd, (struct sockaddr*)&listen_addr, sizeof(listen_addr));
    listen(listen_fd, 128);

    // Handle incoming connections
    while (1) {
        int client_fd = accept(listen_fd, NULL, NULL);
        
        pid_t pid = fork();
        if (pid == 0) {
            // I am child. I must serve my client 

            // Echo incoming data until client closes the connection
            char buff[256];
            while (1) {
                if (recv(client_fd, buff, sizeof(buff), 0) <= 0)
                    break;
                if (send(client_fd, buff, sizeof(buff), 0) < 0)
                    break;
            }
            close(client_fd);
            exit(EXIT_SUCCESS);
        }

        // I am parent. I must make more children to serve clients
    } 

    close(listen_fd);
    return 0;
}