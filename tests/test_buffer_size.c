#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <sys/socket.h>
#include <unistd.h>

#include "tantalum/socket.h"

int main(void) {
    int failures = 0;

    printf("=== Socket Buffer Size Tests ===\n\n");

    int fd = tantalum_socket_create(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        perror("tantalum_socket_create() failed");
        return 1;
    }

    /* Default receive buffer size > 0 */
    {
        int rcv_buf = tantalum_socket_get_receive_buffer_size(fd);
        if (rcv_buf <= 0) {
            fprintf(stderr, "[FAIL] Default receive buffer size expected > 0, got %d\n", rcv_buf);
            failures++;
        } else {
            printf("[PASS] Default receive buffer size (%d bytes)\n", rcv_buf);
        }
    }

    /* Default send buffer size > 0 */
    {
        int snd_buf = tantalum_socket_get_send_buffer_size(fd);
        if (snd_buf <= 0) {
            fprintf(stderr, "[FAIL] Default send buffer size expected > 0, got %d\n", snd_buf);
            failures++;
        } else {
            printf("[PASS] Default send buffer size (%d bytes)\n", snd_buf);
        }
    }

    /* Set receive buffer size to 65536 bytes */
    {
        const int req_rcv = 65536;
        if (tantalum_socket_set_receive_buffer_size(fd, req_rcv) != 0) {
            perror("[FAIL] Set receive buffer size");
            failures++;
        } else {
            int actual_rcv = tantalum_socket_get_receive_buffer_size(fd);
            if (actual_rcv < req_rcv) {
                fprintf(stderr, "[FAIL] Get receive buffer size expected >= %d, got %d\n",
                        req_rcv, actual_rcv);
                failures++;
            } else {
                printf("[PASS] Set/get receive buffer size (requested=%d, actual=%d)\n",
                       req_rcv, actual_rcv);
            }
        }
    }

    /* Set send buffer size to 131072 bytes */
    {
        const int req_snd = 131072;
        if (tantalum_socket_set_send_buffer_size(fd, req_snd) != 0) {
            perror("[FAIL] Set send buffer size");
            failures++;
        } else {
            int actual_snd = tantalum_socket_get_send_buffer_size(fd);
            if (actual_snd < req_snd) {
                fprintf(stderr, "[FAIL] Get send buffer size expected >= %d, got %d\n",
                        req_snd, actual_snd);
                failures++;
            } else {
                printf("[PASS] Set/get send buffer size (requested=%d, actual=%d)\n",
                       req_snd, actual_snd);
            }
        }
    }

    /* Invalid sizes (0 and negative) -> -1, EINVAL */
    {
        errno = 0;
        int rc_rcv_zero = tantalum_socket_set_receive_buffer_size(fd, 0);
        int err_rcv_zero = errno;

        errno = 0;
        int rc_snd_neg = tantalum_socket_set_send_buffer_size(fd, -4096);
        int err_snd_neg = errno;

        if (rc_rcv_zero != -1 || err_rcv_zero != EINVAL ||
            rc_snd_neg != -1 || err_snd_neg != EINVAL) {
            fprintf(stderr,
                    "[FAIL] Invalid size expected -1/EINVAL (rcv_zero=%d/%d, snd_neg=%d/%d)\n",
                    rc_rcv_zero, err_rcv_zero, rc_snd_neg, err_snd_neg);
            failures++;
        } else {
            printf("[PASS] Invalid buffer sizes rejected with EINVAL\n");
        }
    }

    tantalum_socket_close(fd);

    /* Invalid descriptor (-1) -> -1, EBADF */
    {
        errno = 0;
        int set_rc = tantalum_socket_set_receive_buffer_size(-1, 8192);
        int set_err = errno;
        errno = 0;
        int get_rc = tantalum_socket_get_send_buffer_size(-1);
        int get_err = errno;

        if (set_rc != -1 || set_err != EBADF || get_rc != -1 || get_err != EBADF) {
            fprintf(stderr, "[FAIL] Invalid descriptor expected -1/EBADF (set=%d/%d, get=%d/%d)\n",
                    set_rc, set_err, get_rc, get_err);
            failures++;
        } else {
            printf("[PASS] Invalid descriptor rejected with EBADF\n");
        }
    }

    printf("\n");
    if (failures > 0) {
        fprintf(stderr, "%d buffer size test(s) failed.\n", failures);
        return 1;
    }

    printf("All buffer size tests passed.\n");
    return 0;
}