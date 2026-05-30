#include "shared.h"
#include <liburing.h>
#include <limits.h>

#define RING_SIZE 256

enum op {
    OP_SETOPT,
    OP_BIND,
    OP_LISTEN,
    OP_ACCEPT,
    OP_SEND,
    OP_RECV,
    OP_CLOSE
};

uintptr_t pack_ints(int a, int b) {
    assert(sizeof(int)*2 == sizeof(uintptr_t));
    return (((uintptr_t)a) << (sizeof(int)*8)) | ((uintptr_t)b);
}

void unpack_ints(uintptr_t ptr, int *a, int *b) {
    assert(sizeof(int)*2 == sizeof(uintptr_t));
    *a = (int)(ptr >> (sizeof(int)*8));
    *b = (int)(ptr);
}
void prep_listener_setup(struct io_uring *ring, int fd, struct sockaddr *addr) {
    // Set resuse address
    struct io_uring_sqe *sqe = io_uring_get_sqe(ring);
    if (sqe == NULL)
        fatal_error("io_uring_get_sqe()");
    int opt = 1;
    io_uring_prep_cmd_sock(sqe, SOCKET_URING_OP_SETSOCKOPT, fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    io_uring_sqe_set_flags(sqe,
        IOSQE_IO_LINK |         // Performed in order with the next event
        IOSQE_CQE_SKIP_SUCCESS  // There is nothing to do if this succeeds
    );
    io_uring_sqe_set_data64(sqe, pack_ints(fd, OP_SETOPT));

    // Set reuse port
    sqe = io_uring_get_sqe(ring);
    if (sqe == NULL)
        fatal_error("io_uring_get_sqe()");
    io_uring_prep_cmd_sock(sqe, SOCKET_URING_OP_SETSOCKOPT, fd, SOL_SOCKET, SO_REUSEPORT, &opt, sizeof(opt));
    io_uring_sqe_set_flags(sqe, IOSQE_IO_LINK |  IOSQE_CQE_SKIP_SUCCESS);
    io_uring_sqe_set_data64(sqe, pack_ints(fd, OP_SETOPT));

    // Bind
    sqe = io_uring_get_sqe(ring);
    if (sqe == NULL)
        fatal_error("io_uring_get_sqe()");
    io_uring_prep_bind(sqe, fd, addr, sizeof(*addr));
    io_uring_sqe_set_flags(sqe, IOSQE_IO_LINK |  IOSQE_CQE_SKIP_SUCCESS);
    io_uring_sqe_set_data64(sqe, pack_ints(fd, OP_BIND));

    // Listen
    sqe = io_uring_get_sqe(ring);
    if (sqe == NULL)
        fatal_error("io_uring_get_sqe()");
    io_uring_prep_listen(sqe, fd, BACKLOG_SIZE);
    io_uring_sqe_set_flags(sqe, IOSQE_IO_LINK |  IOSQE_CQE_SKIP_SUCCESS);
    io_uring_sqe_set_data64(sqe, pack_ints(fd, OP_LISTEN));
}

void prep_accept(struct io_uring *ring, int fd) {
    struct io_uring_sqe *sqe = io_uring_get_sqe(ring);
    if (sqe == NULL)
        fatal_error("io_uring_get_sqe()");
    io_uring_prep_accept(sqe, fd, NULL, NULL, SOCK_NONBLOCK); // TODO: Check if setting the NONBLOCK flag is something I can do
    io_uring_sqe_set_data64(sqe, pack_ints(fd, OP_ACCEPT));
}

#define BUFFER_COUNT 256
#define BUFFER_SIZE 4096

typedef struct {
    char data[BUFFER_SIZE];
    int used;
} buffer_t;

buffer_t recv_buffers[BUFFER_COUNT];
int buffer_next = 0;

char *get_buffer() {
    char *buf = recv_buffers[buffer_next].data;
    buffer_next = (buffer_next + 1) % BUFFER_COUNT;
    return buf;
}

void prep_recv(struct io_uring *ring, int fd) {
    char *buf = get_buffer();

    struct io_uring_sqe *sqe = io_uring_get_sqe(ring);
    if (sqe == NULL)
        fatal_error("io_uring_get_sqe()");
    io_uring_prep_recv(sqe, fd, buf, BUFFER_SIZE, 0);
    io_uring_sqe_set_data64(sqe, pack_ints(fd, OP_RECV));
}

void prep_send(struct io_uring *ring, int fd) {
    struct io_uring_sqe *sqe = io_uring_get_sqe(ring);
    if (sqe == NULL)
        fatal_error("io_uring_get_sqe()");
    io_uring_prep_send(sqe, fd, PLAINTEXT_RESPONSE, strlen(PLAINTEXT_RESPONSE), 0);
    io_uring_sqe_set_flags(sqe, IOSQE_CQE_SKIP_SUCCESS);
    io_uring_sqe_set_data64(sqe, pack_ints(fd, OP_SEND));
}

void prep_close(struct io_uring *ring, int fd) {
    printf("disconn fd:%d\n", fd);

    struct io_uring_sqe *sqe = io_uring_get_sqe(ring);
    if (sqe == NULL)
        fatal_error("io_uring_get_sqe()");
    io_uring_prep_close(sqe, fd);
    sqe->flags = IOSQE_CQE_SKIP_SUCCESS;
    sqe->user_data = pack_ints(fd, OP_CLOSE);
}

int main() {
    // Init ring
    struct io_uring ring;
    int res = io_uring_queue_init(RING_SIZE, &ring, 0);
    if (res < 0) {
        errno = -res;
        fatal_error("io_uring_queue_init()");
    }
    
    // Queue events to create listener
    int listener_fd = socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK, 0);
    if (listener_fd < 0)
        fatal_error("socket()");

    struct sockaddr_in listen_addr = {
        .sin_family = AF_INET,
        .sin_port = htons(PORT),
        .sin_addr = {INADDR_ANY}
    };
    prep_listener_setup(&ring, listener_fd, (struct sockaddr*)&listen_addr);

    prep_accept(&ring, listener_fd);
    
    // Event loop
    while (io_uring_submit_and_wait(&ring, 1) > 0) {
        struct io_uring_cqe *cqe;
        int res = io_uring_peek_cqe(&ring, &cqe);
        if (res != 0)
            fatal_error("io_uring_peek_cqe()");

        int fd, op; //TODO: Replace with iouring function get_data
        unpack_ints(io_uring_cqe_get_data64(cqe), &fd, &op);
        switch (op) {
        case OP_SETOPT: // Only returns cqe on failure
            errno = -cqe->res;
            fatal_error("setsockopt() event");
            break;
        case OP_BIND:
            errno = -cqe->res;
            fatal_error("bind() event");
            break;
        case OP_LISTEN:
            errno = -cqe->res;
            fatal_error("listen() event");
            break;
        case OP_ACCEPT:
            printf("Accept!\n");

            if (cqe->res < 0) {
                errno = -cqe->res;
                fatal_error("accept() event");
            }
            prep_accept(&ring, fd);
            prep_recv(&ring, cqe->res);
            break;
        case OP_RECV:
            printf("Recv!\n");
            printf("fd:%d\n", fd);
            
            if (cqe->res <= 0) {
                if (cqe->res < 0 && -cqe->res != ECONNRESET) {
                    errno = -cqe->res;
                    fatal_error("recv() event");
                } else {
                    printf("res: %d\n", cqe->res);
                    prep_close(&ring, fd);
                    break;
                }
            }

            prep_recv(&ring, fd);
            prep_send(&ring, fd);
            break;
        case OP_SEND:
            printf("Send!\n");

            errno = -cqe->res;
            if (errno != ECONNREFUSED)
                fatal_error("send() event");
            else
                prep_close(&ring, fd);
            break;
        case OP_CLOSE:
            break;
        default:
            assert(0);
        }

        io_uring_cqe_seen(&ring, cqe);
        printf("end\n");
    }

    fatal_error("io_uring_submit_and_wait()");
}