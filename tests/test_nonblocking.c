#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include "tantalum/socket.h"
#include "tantalum/address.h"

static int test_default_state(void) {
    int fd = tantalum_socket_create(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        perror("Failed to create socket for default state test");
        return 1;
    }

    int nb = tantalum_socket_get_nonblocking(fd);
    tantalum_socket_close(fd);

    if (nb != 0) {
        fprintf(stderr, "Expected default non-blocking state 0, got %d\n", nb);
        return 1;
    }

    printf("Default socket non-blocking state verified (0).\n");
    return 0;
}

static int test_enable_disable_and_preserve_flags(void) {
    int fd = tantalum_socket_create(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        perror("Failed to create socket for enable/disable test");
        return 1;
    }

    /* Set a secondary file status flag (O_APPEND) to confirm it is not cleared */
    int orig_flags = fcntl(fd, F_GETFL);
    if (orig_flags < 0 || fcntl(fd, F_SETFL, orig_flags | O_APPEND) < 0) {
        perror("Failed to set initial O_APPEND flag");
        tantalum_socket_close(fd);
        return 1;
    }

    if (tantalum_socket_set_nonblocking(fd, 1) != 0) {
        perror("Failed to enable non-blocking mode");
        tantalum_socket_close(fd);
        return 1;
    }

    if (tantalum_socket_get_nonblocking(fd) != 1) {
        fprintf(stderr, "Expected getter to return 1 after enabling non-blocking mode.\n");
        tantalum_socket_close(fd);
        return 1;
    }

    if (tantalum_socket_set_nonblocking(fd, 0) != 0) {
        perror("Failed to disable non-blocking mode");
        tantalum_socket_close(fd);
        return 1;
    }

    if (tantalum_socket_get_nonblocking(fd) != 0) {
        fprintf(stderr, "Expected getter to return 0 after disabling non-blocking mode.\n");
        tantalum_socket_close(fd);
        return 1;
    }

    int after_flags = fcntl(fd, F_GETFL);
    tantalum_socket_close(fd);

    if (after_flags < 0) {
        perror("Failed to read flags after disabling non-blocking mode");
        return 1;
    }

    if (!(after_flags & O_APPEND)) {
        fprintf(stderr, "Expected O_APPEND flag to remain set after toggling O_NONBLOCK.\n");
        return 1;
    }

    printf("Enable/disable non-blocking mode and flag preservation verified.\n");
    return 0;
}

static int test_repeated_toggles(void) {
    int fd = tantalum_socket_create(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        perror("Failed to create socket for repeated toggle test");
        return 1;
    }

    if (tantalum_socket_set_nonblocking(fd, 1) != 0 ||
        tantalum_socket_get_nonblocking(fd) != 1) {
        fprintf(stderr, "First enable call failed.\n");
        tantalum_socket_close(fd);
        return 1;
    }

    if (tantalum_socket_set_nonblocking(fd, 42) != 0 ||
        tantalum_socket_get_nonblocking(fd) != 1) {
        fprintf(stderr, "Second (nonzero=42) enable call failed.\n");
        tantalum_socket_close(fd);
        return 1;
    }

    if (tantalum_socket_set_nonblocking(fd, 0) != 0 ||
        tantalum_socket_get_nonblocking(fd) != 0) {
        fprintf(stderr, "First disable call failed.\n");
        tantalum_socket_close(fd);
        return 1;
    }

    if (tantalum_socket_set_nonblocking(fd, 0) != 0 ||
        tantalum_socket_get_nonblocking(fd) != 0) {
        fprintf(stderr, "Second disable call failed.\n");
        tantalum_socket_close(fd);
        return 1;
    }

    tantalum_socket_close(fd);
    printf("Repeated non-blocking enable/disable calls verified (final state: blocking).\n");
    return 0;
}

static int test_nonblocking_udp_recvfrom(void) {
    int fd = tantalum_socket_create(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) {
        perror("Failed to create UDP socket for non-blocking recvfrom test");
        return 1;
    }

    struct sockaddr_in bind_addr;
    if (tantalum_address_parse_ipv4("127.0.0.1", &bind_addr, 0) < 0 ||
        tantalum_socket_bind(fd, (struct sockaddr *)&bind_addr, sizeof(bind_addr)) < 0) {
        perror("Failed to bind UDP socket to 127.0.0.1");
        tantalum_socket_close(fd);
        return 1;
    }

    if (tantalum_socket_set_nonblocking(fd, 1) != 0) {
        perror("Failed to set UDP socket non-blocking");
        tantalum_socket_close(fd);
        return 1;
    }

    char buf[32];
    errno = 0;
    ssize_t n = tantalum_socket_recvfrom(fd, buf, sizeof(buf), 0, NULL, NULL);
    int saved_errno = errno;
    tantalum_socket_close(fd);

    if (n != -1 || (saved_errno != EAGAIN && saved_errno != EWOULDBLOCK)) {
        fprintf(stderr, "Expected -1 with EAGAIN/EWOULDBLOCK on empty non-blocking recvfrom; got n=%zd, errno=%d (%s)\n",
                n, saved_errno, strerror(saved_errno));
        return 1;
    }

    printf("Non-blocking UDP recvfrom on empty socket returned -1 with errno=%d (%s).\n",
           saved_errno, strerror(saved_errno));
    return 0;
}

static int test_invalid_descriptor(void) {
    errno = 0;
    int get_rc = tantalum_socket_get_nonblocking(-1);
    int get_err = errno;
    if (get_rc != -1 || get_err != EBADF) {
        fprintf(stderr, "Expected get_nonblocking(-1) -> -1 with EBADF; got rc=%d, errno=%d (%s)\n",
                get_rc, get_err, strerror(get_err));
        return 1;
    }

    errno = 0;
    int set_rc = tantalum_socket_set_nonblocking(-1, 1);
    int set_err = errno;
    if (set_rc != -1 || set_err != EBADF) {
        fprintf(stderr, "Expected set_nonblocking(-1, 1) -> -1 with EBADF; got rc=%d, errno=%d (%s)\n",
                set_rc, set_err, strerror(set_err));
        return 1;
    }

    printf("Invalid descriptor (-1) preserved EBADF for both getter and setter.\n");
    return 0;
}

int main(void) {
    int failures = 0;

    printf("Starting Tantalum non-blocking socket tests...\n");
    failures += test_default_state();
    failures += test_enable_disable_and_preserve_flags();
    failures += test_repeated_toggles();
    failures += test_nonblocking_udp_recvfrom();
    failures += test_invalid_descriptor();

    if (failures > 0) {
        printf("Non-blocking socket tests completed with %d failure(s).\n", failures);
        return 1;
    }

    printf("All non-blocking socket tests completed successfully.\n");
    return 0;
}