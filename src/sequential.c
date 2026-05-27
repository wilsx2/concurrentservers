#include "shared.h"
#include <unistd.h>
#include <assert.h>

int main() {
    // Create socket listener
    int listen_fd = create_listener();

    // Handle incoming connections
    while (1) {
        int client_fd = accept(listen_fd, NULL, NULL);
        assert(client_fd > -1);
        
        handle_client_loop(client_fd);
    } 

    return 0;
}