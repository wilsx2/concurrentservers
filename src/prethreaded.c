#include "shared.h"
#include <pthread.h>
#include <unistd.h>
#include <assert.h>
#include <stddef.h>

#define SIZE_OF_THREAD_POOL 16

struct context {
    pthread_mutex_t lock;
    int listen_fd;
};

void* threaded_server_loop(void* ptr) {
    struct context* ctx = ptr;
    while (1) {
        pthread_mutex_lock(&ctx->lock);
        int client_fd = accept(ctx->listen_fd, NULL, NULL);
        pthread_mutex_unlock(&ctx->lock);
        if (client_fd < 0)
            fatal_error("accept()");

        handle_client_loop(client_fd);
    } 

    pthread_exit(NULL);
}

int main() {
    struct context ctx;
    pthread_mutex_init(&ctx.lock, NULL);
    ctx.listen_fd = create_listener();

    pthread_t workers[SIZE_OF_THREAD_POOL];
    for (int i = 0; i < SIZE_OF_THREAD_POOL; ++i) {
        pthread_create(workers + i, NULL, threaded_server_loop, &ctx);
    }
    close(ctx.listen_fd);

    // I will continue to run until I am stopped.
    while(1);
    return 0;
}