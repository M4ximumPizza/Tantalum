#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include "tantalum/socket.h"
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

static int socket_set_timeout(int socket_fd, int option, int timeout_ms) {
    if (timeout_ms < 0) {
        errno = EINVAL;
        return -1;
    }

    struct timeval tv;
    memset(&tv, 0, sizeof(tv));
    tv.tv_sec = (time_t)(timeout_ms / 1000);
    tv.tv_usec = (suseconds_t)((timeout_ms % 1000) * 1000);

    return setsockopt(socket_fd, SOL_SOCKET, option, &tv, sizeof(tv));
}

static int socket_get_timeout(int socket_fd, int option) {
    struct timeval tv;
    socklen_t length = sizeof(tv);

    memset(&tv, 0, sizeof(tv));
    if (getsockopt(socket_fd, SOL_SOCKET, option, &tv, &length) < 0) {
        return -1;
    }

    long long total_ms = ((long long)tv.tv_sec * 1000LL) + ((long long)tv.tv_usec / 1000LL);
    if (total_ms < 0) {
        return 0;
    }
    if (total_ms > INT_MAX) {
        return INT_MAX;
    }

    return (int)total_ms;
}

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

ssize_t tantalum_socket_sendto(
    int sockfd,
    const void *buf,
    size_t len,
    int flags,
    const struct sockaddr *dest_addr,
    socklen_t addrlen
) {
    if (sockfd < 0 || dest_addr == NULL || addrlen == 0 || (len > 0 && buf == NULL)) {
        errno = EINVAL;
        return -1;
    }

    return sendto(sockfd, buf, len, flags, dest_addr, addrlen);
}

ssize_t tantalum_socket_recvfrom(
    int sockfd,
    void *buf,
    size_t len,
    int flags,
    struct sockaddr *src_addr,
    socklen_t *addrlen
) {
    if (sockfd < 0 || (len > 0 && buf == NULL)) {
        errno = EINVAL;
        return -1;
    }

    if (src_addr != NULL && (addrlen == NULL || *addrlen == 0)) {
        errno = EINVAL;
        return -1;
    }

    return recvfrom(sockfd, buf, len, flags, src_addr, addrlen);
}

int tantalum_socket_poll(
    struct pollfd *fds,
    nfds_t nfds,
    int timeout
) {
    return poll(fds, nfds, timeout);
}

int tantalum_socket_get_nonblocking(int socket_fd) {
    int flags = fcntl(socket_fd, F_GETFL);
    if (flags < 0) {
        return -1;
    }

    return (flags & O_NONBLOCK) ? 1 : 0;
}

int tantalum_socket_set_nonblocking(int socket_fd, int enabled) {
    int flags = fcntl(socket_fd, F_GETFL);
    if (flags < 0) {
        return -1;
    }

    if (enabled != 0) {
        flags |= O_NONBLOCK;
    } else {
        flags &= ~O_NONBLOCK;
    }

    if (fcntl(socket_fd, F_SETFL, flags) < 0) {
        return -1;
    }

    return 0;
}

int tantalum_socket_set_receive_timeout(int socket_fd, int timeout_ms) {
    return socket_set_timeout(socket_fd, SO_RCVTIMEO, timeout_ms);
}

int tantalum_socket_get_receive_timeout(int socket_fd) {
    return socket_get_timeout(socket_fd, SO_RCVTIMEO);
}

int tantalum_socket_set_send_timeout(int socket_fd, int timeout_ms) {
    return socket_set_timeout(socket_fd, SO_SNDTIMEO, timeout_ms);
}

int tantalum_socket_get_send_timeout(int socket_fd) {
    return socket_get_timeout(socket_fd, SO_SNDTIMEO);
}

int tantalum_socket_set_receive_buffer_size(int socket_fd, int size) {
    if (size <= 0) {
        errno = EINVAL;
        return -1;
    }

    return setsockopt(socket_fd, SOL_SOCKET, SO_RCVBUF, &size, sizeof(size));
}

int tantalum_socket_get_receive_buffer_size(int socket_fd) {
    int size = 0;
    socklen_t length = sizeof(size);

    if (getsockopt(socket_fd, SOL_SOCKET, SO_RCVBUF, &size, &length) < 0) {
        return -1;
    }

    return size;
}

int tantalum_socket_set_send_buffer_size(int socket_fd, int size) {
    if (size <= 0) {
        errno = EINVAL;
        return -1;
    }

    return setsockopt(socket_fd, SOL_SOCKET, SO_SNDBUF, &size, sizeof(size));
}

int tantalum_socket_get_send_buffer_size(int socket_fd) {
    int size = 0;
    socklen_t length = sizeof(size);

    if (getsockopt(socket_fd, SOL_SOCKET, SO_SNDBUF, &size, &length) < 0) {
        return -1;
    }

    return size;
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