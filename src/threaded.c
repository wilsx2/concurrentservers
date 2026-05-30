#include "shared.h"
#include <pthread.h>
#include <stdint.h>
#include <unistd.h>
#include <stdlib.h>
#include <assert.h>

void *threaded_handle_client_loop(void *ptr) {
    pthread_detach(pthread_self()); // The OS can free my resources
    handle_client_loop((int)((uintptr_t) ptr));
    pthread_exit(NULL);
}

int main() {
    int listener_fd = create_listener();

    while (1) {
        uintptr_t client_fd = accept(listener_fd, NULL, NULL);

        pthread_t worker;
        int res = pthread_create(&worker, NULL, threaded_handle_client_loop, (void *)client_fd);
        assert(res > -1);
        close(client_fd);
    } 

    return 0;
}