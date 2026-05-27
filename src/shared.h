#include <sys/socket.h>
#include <netinet/in.h>
#include <assert.h>
#include <unistd.h>

int create_listener() {
    int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    assert(listen_fd > -1);

    int enable = 1;
    int res = setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &enable, sizeof(int));
    assert(res > -1);
    res = setsockopt(listen_fd, SOL_SOCKET, SO_REUSEPORT, &enable, sizeof(int)); // Thundering Herd
    assert(res > -1);

    struct sockaddr_in listen_addr = {
        .sin_family = AF_INET,
        .sin_port = htons(5555),
        .sin_addr = {INADDR_ANY}
    };
    res = bind(listen_fd, (struct sockaddr*)&listen_addr, sizeof(listen_addr));
    assert(res > -1);
    res = listen(listen_fd, 128);
    assert(res > -1);

    return listen_fd;
}

void handle_client_loop(int client_fd) {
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