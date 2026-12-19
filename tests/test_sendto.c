#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <poll.h>
#include "tantalum/socket.h"
#include "tantalum/address.h"

#define LARGE_PAYLOAD_SIZE 2048

static int wait_readable(int fd, int timeout_ms) {
    struct pollfd pfd = {
        .fd = fd,
        .events = POLLIN
    };
    int rc = poll(&pfd, 1, timeout_ms);
    if (rc <= 0 || !(pfd.revents & POLLIN)) {
        return -1;
    }
    return 0;
}

static int test_ipv4_udp_transmission(void) {
    int recv_fd = -1;
    int send_fd = -1;
    struct sockaddr_in bind_addr;
    struct sockaddr_in dest_addr;
    struct sockaddr_in bound_local;
    socklen_t local_len = sizeof(bound_local);
    int failures = 0;

    recv_fd = tantalum_socket_create(AF_INET, SOCK_DGRAM, 0);
    if (recv_fd < 0) {
        perror("Failed to create IPv4 UDP receiver socket");
        return 1;
    }

    if (tantalum_address_parse_ipv4("127.0.0.1", &bind_addr, 0) < 0) {
        perror("Failed to parse IPv4 bind address");
        tantalum_socket_close(recv_fd);
        return 1;
    }

    if (tantalum_socket_bind(recv_fd, (struct sockaddr *)&bind_addr, sizeof(bind_addr)) < 0) {
        perror("Failed to bind IPv4 UDP receiver socket");
        tantalum_socket_close(recv_fd);
        return 1;
    }

    memset(&bound_local, 0, sizeof(bound_local));
    if (tantalum_socket_get_local_address(recv_fd, (struct sockaddr *)&bound_local, &local_len) < 0) {
        perror("Failed to query bound local IPv4 address");
        tantalum_socket_close(recv_fd);
        return 1;
    }

    if (tantalum_address_parse_ipv4("127.0.0.1", &dest_addr, ntohs(bound_local.sin_port)) < 0) {
        perror("Failed to parse IPv4 destination address");
        tantalum_socket_close(recv_fd);
        return 1;
    }

    send_fd = tantalum_socket_create(AF_INET, SOCK_DGRAM, 0);
    if (send_fd < 0) {
        perror("Failed to create IPv4 UDP sender socket");
        tantalum_socket_close(recv_fd);
        return 1;
    }

    /* 1. Standard message: "Hello from Tantalum!" */
    {
        const char *msg = "Hello from Tantalum!";
        size_t msg_len = strlen(msg);
        char out_buf[128] = {0};
        struct sockaddr_storage src_addr;
        socklen_t src_len = sizeof(src_addr);

        ssize_t sent = tantalum_socket_sendto(
            send_fd, msg, msg_len, 0,
            (const struct sockaddr *)&dest_addr, sizeof(dest_addr)
        );
        if (sent != (ssize_t)msg_len) {
            fprintf(stderr, "Expected to send %zu bytes, sent %zd\n", msg_len, sent);
            failures++;
        } else if (wait_readable(recv_fd, 2000) < 0) {
            fprintf(stderr, "Timed out waiting for IPv4 datagram.\n");
            failures++;
        } else {
            ssize_t recvd = recvfrom(
                recv_fd, out_buf, sizeof(out_buf) - 1, 0,
                (struct sockaddr *)&src_addr, &src_len
            );
            if (recvd != (ssize_t)msg_len || memcmp(out_buf, msg, msg_len) != 0) {
                fprintf(stderr, "IPv4 payload mismatch (recvd=%zd, got=\"%s\").\n", recvd, out_buf);
                failures++;
            } else {
                printf("IPv4 UDP message verified: \"%s\" (%zd bytes)\n", out_buf, recvd);
            }
        }
    }

    /* 2. Empty datagram (0 bytes) */
    {
        char empty_buf[1] = {0};
        ssize_t sent = tantalum_socket_sendto(
            send_fd, empty_buf, 0, 0,
            (const struct sockaddr *)&dest_addr, sizeof(dest_addr)
        );
        if (sent != 0) {
            fprintf(stderr, "Expected 0 bytes sent for empty datagram, got %zd\n", sent);
            failures++;
        } else if (wait_readable(recv_fd, 2000) < 0) {
            fprintf(stderr, "Timed out waiting for empty IPv4 datagram.\n");
            failures++;
        } else {
            char rx_probe[8];
            ssize_t recvd = recvfrom(recv_fd, rx_probe, sizeof(rx_probe), 0, NULL, NULL);
            if (recvd != 0) {
                fprintf(stderr, "Expected 0-byte datagram on recvfrom, got %zd\n", recvd);
                failures++;
            } else {
                printf("IPv4 empty datagram (0 bytes) verified.\n");
            }
        }
    }

    /* 3. Larger payload */
    {
        unsigned char large_tx[LARGE_PAYLOAD_SIZE];
        unsigned char large_rx[LARGE_PAYLOAD_SIZE];

        for (size_t i = 0; i < LARGE_PAYLOAD_SIZE; i++) {
            large_tx[i] = (unsigned char)(i & 0xFF);
        }
        memset(large_rx, 0, sizeof(large_rx));

        ssize_t sent = tantalum_socket_sendto(
            send_fd, large_tx, sizeof(large_tx), 0,
            (const struct sockaddr *)&dest_addr, sizeof(dest_addr)
        );
        if (sent != (ssize_t)sizeof(large_tx)) {
            fprintf(stderr, "Expected %zu bytes sent for large datagram, got %zd\n",
                    sizeof(large_tx), sent);
            failures++;
        } else if (wait_readable(recv_fd, 2000) < 0) {
            fprintf(stderr, "Timed out waiting for large IPv4 datagram.\n");
            failures++;
        } else {
            ssize_t recvd = recvfrom(recv_fd, large_rx, sizeof(large_rx), 0, NULL, NULL);
            if (recvd != (ssize_t)sizeof(large_tx) ||
                memcmp(large_tx, large_rx, sizeof(large_tx)) != 0) {
                fprintf(stderr, "Large IPv4 datagram mismatch (recvd=%zd).\n", recvd);
                failures++;
            } else {
                printf("IPv4 large datagram (%zd bytes) verified.\n", recvd);
            }
        }
    }

    /* 4. Invalid socket descriptor */
    {
        const char *probe = "invalid fd test";
        errno = 0;
        ssize_t res = tantalum_socket_sendto(
            -1, probe, strlen(probe), 0,
            (const struct sockaddr *)&dest_addr, sizeof(dest_addr)
        );
        if (res != -1 || errno == 0) {
            fprintf(stderr, "Expected -1 with errno set for invalid sockfd, got %zd (errno=%d)\n",
                    res, errno);
            failures++;
        } else {
            printf("Invalid socket descriptor rejected cleanly (errno=%d: %s).\n",
                   errno, strerror(errno));
        }
    }

    tantalum_socket_close(send_fd);
    tantalum_socket_close(recv_fd);
    return failures;
}

static int test_ipv6_udp_transmission(void) {
    int recv_fd = -1;
    int send_fd = -1;
    struct sockaddr_in6 bind_addr;
    struct sockaddr_in6 dest_addr;
    struct sockaddr_in6 bound_local;
    socklen_t local_len = sizeof(bound_local);

    recv_fd = tantalum_socket_create(AF_INET6, SOCK_DGRAM, 0);
    if (recv_fd < 0) {
        if (errno == EAFNOSUPPORT || errno == EPROTONOSUPPORT) {
            printf("IPv6 not supported in this environment; skipping IPv6 UDP test.\n");
            return 0;
        }
        perror("Failed to create IPv6 UDP receiver socket");
        return 1;
    }

    if (tantalum_address_parse_ipv6("::1", &bind_addr, 0) < 0) {
        perror("Failed to parse IPv6 bind address");
        tantalum_socket_close(recv_fd);
        return 1;
    }

    if (tantalum_socket_bind(recv_fd, (struct sockaddr *)&bind_addr, sizeof(bind_addr)) < 0) {
        if (errno == EADDRNOTAVAIL || errno == EAFNOSUPPORT) {
            printf("IPv6 loopback [::1] unavailable; skipping IPv6 UDP test.\n");
            tantalum_socket_close(recv_fd);
            return 0;
        }
        perror("Failed to bind IPv6 UDP receiver socket");
        tantalum_socket_close(recv_fd);
        return 1;
    }

    memset(&bound_local, 0, sizeof(bound_local));
    if (tantalum_socket_get_local_address(recv_fd, (struct sockaddr *)&bound_local, &local_len) < 0) {
        perror("Failed to query bound local IPv6 address");
        tantalum_socket_close(recv_fd);
        return 1;
    }

    if (tantalum_address_parse_ipv6("::1", &dest_addr, ntohs(bound_local.sin6_port)) < 0) {
        perror("Failed to parse IPv6 destination address");
        tantalum_socket_close(recv_fd);
        return 1;
    }

    send_fd = tantalum_socket_create(AF_INET6, SOCK_DGRAM, 0);
    if (send_fd < 0) {
        perror("Failed to create IPv6 UDP sender socket");
        tantalum_socket_close(recv_fd);
        return 1;
    }

    const char *msg = "Hello IPv6 from Tantalum!";
    size_t msg_len = strlen(msg);
    char rx_buf[128] = {0};
    int failures = 0;

    ssize_t sent = tantalum_socket_sendto(
        send_fd, msg, msg_len, 0,
        (const struct sockaddr *)&dest_addr, sizeof(dest_addr)
    );
    if (sent != (ssize_t)msg_len) {
        fprintf(stderr, "IPv6 sendto expected %zu bytes, got %zd\n", msg_len, sent);
        failures++;
    } else if (wait_readable(recv_fd, 2000) < 0) {
        fprintf(stderr, "Timed out waiting for IPv6 datagram.\n");
        failures++;
    } else {
        ssize_t recvd = recvfrom(recv_fd, rx_buf, sizeof(rx_buf) - 1, 0, NULL, NULL);
        if (recvd != (ssize_t)msg_len || memcmp(rx_buf, msg, msg_len) != 0) {
            fprintf(stderr, "IPv6 payload mismatch (recvd=%zd, got=\"%s\").\n", recvd, rx_buf);
            failures++;
        } else {
            printf("IPv6 UDP message verified on [::1]: \"%s\" (%zd bytes)\n", rx_buf, recvd);
        }
    }

    tantalum_socket_close(send_fd);
    tantalum_socket_close(recv_fd);
    return failures;
}

int main(void) {
    int failures = 0;

    printf("Starting Tantalum UDP sendto() tests...\n");
    failures += test_ipv4_udp_transmission();
    failures += test_ipv6_udp_transmission();

    if (failures > 0) {
        printf("UDP sendto() tests completed with %d failure(s).\n", failures);
        return 1;
    }

    printf("All UDP sendto() tests completed successfully.\n");
    return 0;
}