#include "shared.h"
#include <sys/prctl.h>
#include <signal.h>
#include <unistd.h>
#include <stdlib.h>
#include <assert.h>

int main() {
    int listener_fd = create_listener();

    while (1) {
        int client_fd = accept(listener_fd, NULL, NULL);
        
        pid_t pid = fork();
        assert(pid > -1);

        if (pid == 0) {
            close(listener_fd);
            // I am child
            // When my parent dies, there is no point to continue on.
            prctl(PR_SET_PDEATHSIG, SIGKILL); 
            
            // I must serve my client 
            handle_client_loop(client_fd);

            exit(EXIT_SUCCESS);
        }

        close(client_fd);
        // I am parent. I must accept more connections and beget more children to serve them
    } 

    return 0;
}