#include "tantalum/socket.h"
#include <unistd.h>

int tantalum_socket_create(int domain, int type, int protocol) {
    return socket(domain, type, protocol);
}

int tantalum_socket_shutdown(int socket_fd, int how) {
    return shutdown(socket_fd, how);
}

int tantalum_socket_close(int socket_fd) {
    return close(socket_fd);
}

int tantalum_socket_set_option(
    int socket_fd,
    int level,
    int option_name,
    const void *option_value,
    socklen_t option_length
) {
    return setsockopt(socket_fd, level, option_name, option_value, option_length);
}

int tantalum_socket_get_option(
    int socket_fd,
    int level,
    int option_name,
    void *option_value,
    socklen_t *option_length
) {
    return getsockopt(socket_fd, level, option_name, option_value, option_length);
}

int tantalum_socket_bind(
    int socket_fd,
    const struct sockaddr *address,
    socklen_t address_length
) {
    return bind(socket_fd, address, address_length);
}

int tantalum_socket_listen(
    int socket_fd,
    int backlog
) {
    return listen(socket_fd, backlog);
}

int tantalum_socket_accept(
    int socket_fd,
    struct sockaddr *address,
    socklen_t *address_length
) {
    return accept(socket_fd, address, address_length);
}

int tantalum_socket_connect(
    int socket_fd,
    const struct sockaddr *address,
    socklen_t address_length
) {
    return connect(socket_fd, address, address_length);
}

ssize_t tantalum_socket_send(
    int socket_fd,
    const void *buffer,
    size_t length,
    int flags
) {
    return send(socket_fd, buffer, length, flags);
}

ssize_t tantalum_socket_recv(
    int socket_fd,
    void *buffer,
    size_t length,
    int flags
) {
    return recv(socket_fd, buffer, length, flags);
}

int tantalum_socket_get_local_address(
    int socket_fd,
    struct sockaddr *address,
    socklen_t *address_length
) {
    return getsockname(socket_fd, address, address_length);
}

int tantalum_socket_get_peer_address(
    int socket_fd,
    struct sockaddr *address,
    socklen_t *address_length
) {
    return getpeername(socket_fd, address, address_length);
}