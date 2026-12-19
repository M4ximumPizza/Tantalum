#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <time.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <unistd.h>

#include "tantalum/socket.h"
#include "tantalum/address.h"

static int approx_equal_ms(int actual, int expected, int tolerance) {
    int diff = actual - expected;
    if (diff < 0) {
        diff = -diff;
    }
    return diff <= tolerance;
}

static long elapsed_ms_since(const struct timespec *start) {
    struct timespec now;
    if (clock_gettime(CLOCK_MONOTONIC, &now) != 0) {
        return -1;
    }
    long sec_diff = (long)(now.tv_sec - start->tv_sec);
    long nsec_diff = now.tv_nsec - start->tv_nsec;
    return (sec_diff * 1000L) + (nsec_diff / 1000000L);
}

int main(void) {
    int failures = 0;

    printf("=== Socket Timeout Tests ===\n\n");

    int fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) {
        perror("socket() failed");
        return 1;
    }

    /* Default receive timeout -> 0 */
    {
        int rcv_to = tantalum_socket_get_receive_timeout(fd);
        if (rcv_to != 0) {
            fprintf(stderr, "[FAIL] Default receive timeout expected 0, got %d\n", rcv_to);
            failures++;
        } else {
            printf("[PASS] Default receive timeout\n");
        }
    }

    /* Default send timeout -> 0 */
    {
        int snd_to = tantalum_socket_get_send_timeout(fd);
        if (snd_to != 0) {
            fprintf(stderr, "[FAIL] Default send timeout expected 0, got %d\n", snd_to);
            failures++;
        } else {
            printf("[PASS] Default send timeout\n");
        }
    }

    /* Set receive timeout to 1000 ms */
    {
        if (tantalum_socket_set_receive_timeout(fd, 1000) != 0) {
            perror("[FAIL] Set receive timeout");
            failures++;
        } else {
            printf("[PASS] Set receive timeout\n");
        }
    }

    /* Get receive timeout -> ~1000 ms */
    {
        int rcv_to = tantalum_socket_get_receive_timeout(fd);
        if (rcv_to < 0 || !approx_equal_ms(rcv_to, 1000, 50)) {
            fprintf(stderr, "[FAIL] Get receive timeout expected ~1000 ms, got %d\n", rcv_to);
            failures++;
        } else {
            printf("[PASS] Get receive timeout\n");
        }
    }

    /* Set send timeout to 2000 ms */
    {
        if (tantalum_socket_set_send_timeout(fd, 2000) != 0) {
            perror("[FAIL] Set send timeout");
            failures++;
        } else {
            printf("[PASS] Set send timeout\n");
        }
    }

    /* Get send timeout -> ~2000 ms */
    {
        int snd_to = tantalum_socket_get_send_timeout(fd);
        if (snd_to < 0 || !approx_equal_ms(snd_to, 2000, 50)) {
            fprintf(stderr, "[FAIL] Get send timeout expected ~2000 ms, got %d\n", snd_to);
            failures++;
        } else {
            printf("[PASS] Get send timeout\n");
        }
    }

    /* Disable receive timeout -> 0 */
    {
        if (tantalum_socket_set_receive_timeout(fd, 0) != 0 ||
            tantalum_socket_get_receive_timeout(fd) != 0) {
            fprintf(stderr, "[FAIL] Disable receive timeout failed\n");
            failures++;
        } else {
            printf("[PASS] Disable receive timeout\n");
        }
    }

    /* Disable send timeout -> 0 */
    {
        if (tantalum_socket_set_send_timeout(fd, 0) != 0 ||
            tantalum_socket_get_send_timeout(fd) != 0) {
            fprintf(stderr, "[FAIL] Disable send timeout failed\n");
            failures++;
        } else {
            printf("[PASS] Disable send timeout\n");
        }
    }

    /* Negative timeout -> -1, EINVAL */
    {
        errno = 0;
        int rc = tantalum_socket_set_receive_timeout(fd, -1);
        if (rc != -1 || errno != EINVAL) {
            fprintf(stderr, "[FAIL] Negative timeout expected -1/EINVAL, got rc=%d errno=%d\n",
                    rc, errno);
            failures++;
        } else {
            printf("[PASS] Negative timeout rejected\n");
        }
    }

    /* Invalid socket descriptor -> -1, EBADF */
    {
        errno = 0;
        int set_rc = tantalum_socket_set_receive_timeout(-1, 500);
        int set_err = errno;
        errno = 0;
        int get_rc = tantalum_socket_get_receive_timeout(-1);
        int get_err = errno;

        if (set_rc != -1 || set_err != EBADF || get_rc != -1 || get_err != EBADF) {
            fprintf(stderr, "[FAIL] Invalid descriptor expected -1/EBADF (set=%d/%d, get=%d/%d)\n",
                    set_rc, set_err, get_rc, get_err);
            failures++;
        } else {
            printf("[PASS] Invalid descriptor rejected\n");
        }
    }

    close(fd);

    /* Actual receive timeout on bound UDP socket with no incoming data */
    {
        int udp_fd = tantalum_socket_create(AF_INET, SOCK_DGRAM, 0);
        struct sockaddr_in addr;

        if (udp_fd < 0 ||
            tantalum_address_parse_ipv4("127.0.0.1", &addr, 0) < 0 ||
            tantalum_socket_bind(udp_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0 ||
            tantalum_socket_set_receive_timeout(udp_fd, 1000) != 0) {
            perror("[FAIL] Setup for receive timeout expiry test");
            if (udp_fd >= 0) {
                tantalum_socket_close(udp_fd);
            }
            failures++;
        } else {
            char buffer[1024];
            struct timespec start;
            clock_gettime(CLOCK_MONOTONIC, &start);

            errno = 0;
            ssize_t received = recv(udp_fd, buffer, sizeof(buffer), 0);
            int err = errno;
            long elapsed = elapsed_ms_since(&start);

            tantalum_socket_close(udp_fd);

            if (received != -1 || (err != EAGAIN && err != EWOULDBLOCK) || elapsed < 500) {
                fprintf(stderr,
                        "[FAIL] Receive timeout expected -1 with EAGAIN/EWOULDBLOCK after ~1s; got received=%zd, errno=%d, elapsed=%ldms\n",
                        received, err, elapsed);
                failures++;
            } else {
                printf("[PASS] Receive timeout expires\n");
            }
        }
    }

    printf("\n");
    if (failures > 0) {
        fprintf(stderr, "%d timeout test(s) failed.\n", failures);
        return 1;
    }

    printf("All timeout tests passed.\n");
    return 0;
}