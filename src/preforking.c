#include "shared.h"
#include <sys/prctl.h>
#include <sys/wait.h>
#include <signal.h>
#include <unistd.h>
#include <assert.h>

#define SIZE_OF_PROCESS_POOL 64

int main() {
    int listen_fd = create_listener();
    
    for (int i = 0; i < SIZE_OF_PROCESS_POOL; ++i) {
        pid_t pid = fork();
        if (pid < 0)
            fatal_error("fork()");


        if (pid == 0) {
            // I am child. 
            // I must die when my parent dies to prevent resource leakage
            prctl(PR_SET_PDEATHSIG, SIGHUP);

            // I must serve our clients
            while (1) {
                int client_fd = accept(listen_fd, NULL, NULL);
                if (client_fd < 0)
                    fatal_error("accept()");

                handle_client_loop(client_fd);
            } 
            assert(0); // unreachable
        }
        // I am parent. I must beget children to accept connections.
    }

    // I will continue to run until I am stopped.
    while(1);
    return 0;
}