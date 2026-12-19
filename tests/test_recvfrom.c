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

#define LARGE_DGRAM_SIZE 100
#define SMALL_RX_SIZE 20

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

static int test_ipv4_recvfrom_suite(void) {
    int recv_fd = -1;
    int send_fd = -1;
    struct sockaddr_in bind_addr;
    struct sockaddr_in bound_local;
    socklen_t local_len = sizeof(bound_local);
    struct sockaddr_in dest_addr;
    struct sockaddr_in sender_bind;
    struct sockaddr_in sender_bound;
    socklen_t sender_bound_len = sizeof(sender_bound);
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

    memset(&sender_bind, 0, sizeof(sender_bind));
    if (tantalum_address_parse_ipv4("127.0.0.1", &sender_bind, 0) < 0 ||
        tantalum_socket_bind(send_fd, (struct sockaddr *)&sender_bind, sizeof(sender_bind)) < 0) {
        perror("Failed to bind IPv4 UDP sender socket");
        tantalum_socket_close(send_fd);
        tantalum_socket_close(recv_fd);
        return 1;
    }

    memset(&sender_bound, 0, sizeof(sender_bound));
    if (tantalum_socket_get_local_address(send_fd, (struct sockaddr *)&sender_bound, &sender_bound_len) < 0) {
        perror("Failed to query sender local IPv4 address");
        tantalum_socket_close(send_fd);
        tantalum_socket_close(recv_fd);
        return 1;
    }

    /* 1. IPv4 reception + sender IP and port */
    {
        const char *msg = "Hello UDP recvfrom!";
        size_t msg_len = strlen(msg);
        char rx_buf[128] = {0};
        struct sockaddr_in from_addr;
        socklen_t from_len = sizeof(from_addr);
        char from_ip[INET_ADDRSTRLEN] = {0};

        memset(&from_addr, 0, sizeof(from_addr));

        if (tantalum_socket_sendto(
                send_fd, msg, msg_len, 0,
                (const struct sockaddr *)&dest_addr, sizeof(dest_addr)) != (ssize_t)msg_len) {
            perror("IPv4 sendto failed");
            failures++;
        } else if (wait_readable(recv_fd, 2000) < 0) {
            fprintf(stderr, "Timed out waiting for IPv4 datagram.\n");
            failures++;
        } else {
            ssize_t n = tantalum_socket_recvfrom(
                recv_fd, rx_buf, sizeof(rx_buf) - 1, 0,
                (struct sockaddr *)&from_addr, &from_len
            );
            if (n != (ssize_t)msg_len || memcmp(rx_buf, msg, msg_len) != 0) {
                fprintf(stderr, "IPv4 payload mismatch (n=%zd, got=\"%s\").\n", n, rx_buf);
                failures++;
            } else if (from_addr.sin_family != AF_INET ||
                       from_addr.sin_addr.s_addr != sender_bound.sin_addr.s_addr ||
                       from_addr.sin_port != sender_bound.sin_port) {
                fprintf(stderr, "IPv4 sender address/port mismatch (got port %u, expected %u).\n",
                        ntohs(from_addr.sin_port), ntohs(sender_bound.sin_port));
                failures++;
            } else {
                inet_ntop(AF_INET, &from_addr.sin_addr, from_ip, sizeof(from_ip));
                printf("IPv4 received %zd bytes (\"%s\") from %s:%u\n",
                       n, rx_buf, from_ip, ntohs(from_addr.sin_port));
            }
        }
    }

    /* 2. Optional sender address (NULL src_addr and addrlen) */
    {
        const char *msg = "No sender address requested";
        size_t msg_len = strlen(msg);
        char rx_buf[128] = {0};

        if (tantalum_socket_sendto(
                send_fd, msg, msg_len, 0,
                (const struct sockaddr *)&dest_addr, sizeof(dest_addr)) != (ssize_t)msg_len) {
            perror("IPv4 sendto for NULL src_addr failed");
            failures++;
        } else if (wait_readable(recv_fd, 2000) < 0) {
            fprintf(stderr, "Timed out waiting for datagram with NULL src_addr.\n");
            failures++;
        } else {
            ssize_t n = tantalum_socket_recvfrom(recv_fd, rx_buf, sizeof(rx_buf) - 1, 0, NULL, NULL);
            if (n != (ssize_t)msg_len || memcmp(rx_buf, msg, msg_len) != 0) {
                fprintf(stderr, "IPv4 NULL src_addr reception failed (n=%zd).\n", n);
                failures++;
            } else {
                printf("IPv4 reception with NULL src_addr/addrlen verified.\n");
            }
        }
    }

    /* 3. Empty datagram: returns 0 as valid empty datagram, NOT EOF/disconnect */
    {
        char empty_tx[1] = {0};
        char empty_rx[16];
        memset(empty_rx, 'Z', sizeof(empty_rx));

        if (tantalum_socket_sendto(
                send_fd, empty_tx, 0, 0,
                (const struct sockaddr *)&dest_addr, sizeof(dest_addr)) != 0) {
            perror("IPv4 empty sendto failed");
            failures++;
        } else if (wait_readable(recv_fd, 2000) < 0) {
            fprintf(stderr, "Timed out waiting for empty IPv4 datagram.\n");
            failures++;
        } else {
            ssize_t n = tantalum_socket_recvfrom(recv_fd, empty_rx, sizeof(empty_rx), 0, NULL, NULL);
            if (n != 0) {
                fprintf(stderr, "Expected 0 for empty UDP datagram, got %zd\n", n);
                failures++;
            } else {
                printf("IPv4 empty datagram returned 0 (valid empty datagram, not disconnect).\n");
            }
        }
    }

    /* 4. Truncated datagram: 100-byte datagram into 20-byte buffer; remainder discarded */
    {
        unsigned char tx_100[LARGE_DGRAM_SIZE];
        unsigned char rx_20[SMALL_RX_SIZE];
        const char *follow_msg = "SECOND_DATAGRAM";
        char follow_rx[64] = {0};

        for (size_t i = 0; i < sizeof(tx_100); i++) {
            tx_100[i] = (unsigned char)('A' + (i % 26));
        }
        memset(rx_20, 0, sizeof(rx_20));

        if (tantalum_socket_sendto(
                send_fd, tx_100, sizeof(tx_100), 0,
                (const struct sockaddr *)&dest_addr, sizeof(dest_addr)) != (ssize_t)sizeof(tx_100)) {
            perror("100-byte sendto failed");
            failures++;
        } else if (wait_readable(recv_fd, 2000) < 0) {
            fprintf(stderr, "Timed out waiting for 100-byte datagram.\n");
            failures++;
        } else {
            ssize_t n = tantalum_socket_recvfrom(recv_fd, rx_20, sizeof(rx_20), 0, NULL, NULL);
            if (n != (ssize_t)sizeof(rx_20) || memcmp(rx_20, tx_100, sizeof(rx_20)) != 0) {
                fprintf(stderr, "Truncated datagram check failed (n=%zd).\n", n);
                failures++;
            } else {
                /* Send a distinct second datagram and confirm the leftover 80 bytes were dropped */
                if (tantalum_socket_sendto(
                        send_fd, follow_msg, strlen(follow_msg), 0,
                        (const struct sockaddr *)&dest_addr, sizeof(dest_addr)) != (ssize_t)strlen(follow_msg)) {
                    perror("Follow-up sendto failed");
                    failures++;
                } else if (wait_readable(recv_fd, 2000) < 0) {
                    fprintf(stderr, "Timed out waiting for follow-up datagram.\n");
                    failures++;
                } else {
                    ssize_t n2 = tantalum_socket_recvfrom(
                        recv_fd, follow_rx, sizeof(follow_rx) - 1, 0, NULL, NULL
                    );
                    if (n2 != (ssize_t)strlen(follow_msg) ||
                        memcmp(follow_rx, follow_msg, strlen(follow_msg)) != 0) {
                        fprintf(stderr, "Expected discarded remainder; got n2=%zd (\"%s\").\n",
                                n2, follow_rx);
                        failures++;
                    } else {
                        printf("Truncated datagram verified: got %zd/100 bytes, remainder discarded.\n", n);
                    }
                }
            }
        }
    }

    /* 5. Invalid descriptor and invalid arguments */
    {
        char buf[16];
        struct sockaddr_in addr;
        socklen_t len = sizeof(addr);

        errno = 0;
        if (tantalum_socket_recvfrom(-1, buf, sizeof(buf), 0, NULL, NULL) != -1 || errno == 0) {
            fprintf(stderr, "Expected -1 with errno set for invalid descriptor.\n");
            failures++;
        }

        errno = 0;
        if (tantalum_socket_recvfrom(recv_fd, NULL, sizeof(buf), 0, NULL, NULL) != -1 || errno != EINVAL) {
            fprintf(stderr, "Expected -1 with EINVAL for NULL buf when len > 0.\n");
            failures++;
        }

        errno = 0;
        if (tantalum_socket_recvfrom(recv_fd, buf, sizeof(buf), 0, (struct sockaddr *)&addr, NULL) != -1 ||
            errno != EINVAL) {
            fprintf(stderr, "Expected -1 with EINVAL for non-NULL src_addr with NULL addrlen.\n");
            failures++;
        }

        len = 0;
        errno = 0;
        if (tantalum_socket_recvfrom(recv_fd, buf, sizeof(buf), 0, (struct sockaddr *)&addr, &len) != -1 ||
            errno != EINVAL) {
            fprintf(stderr, "Expected -1 with EINVAL for non-NULL src_addr with *addrlen == 0.\n");
            failures++;
        }

        printf("Invalid descriptor and invalid argument checks passed.\n");
    }

    tantalum_socket_close(send_fd);
    tantalum_socket_close(recv_fd);
    return failures;
}

static int test_ipv6_recvfrom_suite(void) {
    int recv_fd = -1;
    int send_fd = -1;
    struct sockaddr_in6 bind_addr;
    struct sockaddr_in6 bound_local;
    socklen_t local_len = sizeof(bound_local);
    struct sockaddr_in6 dest_addr;
    struct sockaddr_in6 sender_bind;
    struct sockaddr_in6 sender_bound;
    socklen_t sender_bound_len = sizeof(sender_bound);
    int failures = 0;

    recv_fd = tantalum_socket_create(AF_INET6, SOCK_DGRAM, 0);
    if (recv_fd < 0) {
        if (errno == EAFNOSUPPORT || errno == EPROTONOSUPPORT) {
            printf("IPv6 not supported in this environment; skipping IPv6 recvfrom test.\n");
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
            printf("IPv6 loopback [::1] unavailable; skipping IPv6 recvfrom test.\n");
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

    memset(&sender_bind, 0, sizeof(sender_bind));
    if (tantalum_address_parse_ipv6("::1", &sender_bind, 0) < 0 ||
        tantalum_socket_bind(send_fd, (struct sockaddr *)&sender_bind, sizeof(sender_bind)) < 0) {
        perror("Failed to bind IPv6 UDP sender socket");
        tantalum_socket_close(send_fd);
        tantalum_socket_close(recv_fd);
        return 1;
    }

    memset(&sender_bound, 0, sizeof(sender_bound));
    if (tantalum_socket_get_local_address(send_fd, (struct sockaddr *)&sender_bound, &sender_bound_len) < 0) {
        perror("Failed to query sender local IPv6 address");
        tantalum_socket_close(send_fd);
        tantalum_socket_close(recv_fd);
        return 1;
    }

    const char *msg = "Hello IPv6 UDP recvfrom!";
    size_t msg_len = strlen(msg);
    char rx_buf[128] = {0};
    struct sockaddr_in6 from_addr;
    socklen_t from_len = sizeof(from_addr);
    char from_ip[INET6_ADDRSTRLEN] = {0};

    memset(&from_addr, 0, sizeof(from_addr));

    if (tantalum_socket_sendto(
            send_fd, msg, msg_len, 0,
            (const struct sockaddr *)&dest_addr, sizeof(dest_addr)) != (ssize_t)msg_len) {
        perror("IPv6 sendto failed");
        failures++;
    } else if (wait_readable(recv_fd, 2000) < 0) {
        fprintf(stderr, "Timed out waiting for IPv6 datagram.\n");
        failures++;
    } else {
        ssize_t n = tantalum_socket_recvfrom(
            recv_fd, rx_buf, sizeof(rx_buf) - 1, 0,
            (struct sockaddr *)&from_addr, &from_len
        );
        if (n != (ssize_t)msg_len || memcmp(rx_buf, msg, msg_len) != 0) {
            fprintf(stderr, "IPv6 recvfrom payload mismatch (n=%zd).\n", n);
            failures++;
        } else if (from_addr.sin6_family != AF_INET6 ||
                   from_addr.sin6_port != sender_bound.sin6_port ||
                   memcmp(&from_addr.sin6_addr, &sender_bound.sin6_addr, sizeof(from_addr.sin6_addr)) != 0) {
            fprintf(stderr, "IPv6 sender address/port mismatch.\n");
            failures++;
        } else {
            inet_ntop(AF_INET6, &from_addr.sin6_addr, from_ip, sizeof(from_ip));
            printf("IPv6 received %zd bytes (\"%s\") from [%s]:%u\n",
                   n, rx_buf, from_ip, ntohs(from_addr.sin6_port));
        }
    }

    tantalum_socket_close(send_fd);
    tantalum_socket_close(recv_fd);
    return failures;
}

int main(void) {
    int failures = 0;

    printf("Starting Tantalum UDP recvfrom() tests...\n");
    failures += test_ipv4_recvfrom_suite();
    failures += test_ipv6_recvfrom_suite();

    if (failures > 0) {
        printf("UDP recvfrom() tests completed with %d failure(s).\n", failures);
        return 1;
    }

    printf("All UDP recvfrom() tests completed successfully.\n");
    return 0;
}