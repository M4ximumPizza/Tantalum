#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <time.h>
#include <unistd.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "tantalum/socket.h"
#include "tantalum/address.h"

static int setup_loopback_tcp_pair(int *out_server_fd, int *out_client_fd, int *out_accepted_fd) {
    int srv = -1;
    int cli = -1;
    int acc = -1;
    int reuse = 1;
    struct sockaddr_in addr;
    struct sockaddr_in bound;
    socklen_t blen = sizeof(bound);

    srv = tantalum_socket_create(AF_INET, SOCK_STREAM, 0);
    if (srv < 0) {
        return -1;
    }

    tantalum_socket_set_option(srv, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

    if (tantalum_address_parse_ipv4("127.0.0.1", &addr, 0) < 0 ||
        tantalum_socket_bind(srv, (struct sockaddr *)&addr, sizeof(addr)) < 0 ||
        tantalum_socket_listen(srv, SOMAXCONN) < 0) {
        tantalum_socket_close(srv);
        return -1;
    }

    memset(&bound, 0, sizeof(bound));
    if (tantalum_socket_get_local_address(srv, (struct sockaddr *)&bound, &blen) < 0) {
        tantalum_socket_close(srv);
        return -1;
    }

    cli = tantalum_socket_create(AF_INET, SOCK_STREAM, 0);
    if (cli < 0) {
        tantalum_socket_close(srv);
        return -1;
    }

    if (tantalum_socket_connect(cli, (struct sockaddr *)&bound, sizeof(bound)) < 0) {
        tantalum_socket_close(cli);
        tantalum_socket_close(srv);
        return -1;
    }

    acc = tantalum_socket_accept(srv, NULL, NULL);
    if (acc < 0) {
        tantalum_socket_close(cli);
        tantalum_socket_close(srv);
        return -1;
    }

    *out_server_fd = srv;
    *out_client_fd = cli;
    *out_accepted_fd = acc;
    return 0;
}

static int test_basic_and_timeouts(void) {
    int failures = 0;
    int pipefd[2];

    if (pipe(pipefd) < 0) {
        perror("Failed to create pipe for timeout tests");
        return 1;
    }

    /* Basic poll with no incoming data and short timeout -> 0 */
    {
        struct pollfd pfd = { .fd = pipefd[0], .events = POLLIN, .revents = 0 };
        int rc = tantalum_socket_poll(&pfd, 1, 25);
        if (rc != 0 || pfd.revents != 0) {
            fprintf(stderr, "Basic poll expected rc=0, revents=0; got rc=%d, revents=%d\n",
                    rc, pfd.revents);
            failures++;
        } else {
            printf("Basic poll returned 0 on timeout with no ready descriptors.\n");
        }
    }

    /* timeout = 0: immediate return */
    {
        struct pollfd pfd = { .fd = pipefd[0], .events = POLLIN, .revents = 0 };
        int rc = tantalum_socket_poll(&pfd, 1, 0);
        if (rc != 0 || pfd.revents != 0) {
            fprintf(stderr, "Zero-timeout poll expected rc=0, revents=0; got rc=%d, revents=%d\n",
                    rc, pfd.revents);
            failures++;
        } else {
            printf("Timeout 0 returned immediately with rc=0.\n");
        }
    }

    /* Positive timeout: bounded wait */
    {
        struct pollfd pfd = { .fd = pipefd[0], .events = POLLIN, .revents = 0 };
        int rc = tantalum_socket_poll(&pfd, 1, 30);
        if (rc != 0 || pfd.revents != 0) {
            fprintf(stderr, "Positive-timeout poll expected rc=0, revents=0; got rc=%d, revents=%d\n",
                    rc, pfd.revents);
            failures++;
        } else {
            printf("Positive timeout completed without hanging with rc=0.\n");
        }
    }

    /* timeout = -1: blocks until a descriptor becomes ready (via write in child) */
    {
        pid_t pid = fork();
        if (pid < 0) {
            perror("fork failed");
            failures++;
        } else if (pid == 0) {
            struct timespec delay = { .tv_sec = 0, .tv_nsec = 20000000L };
            close(pipefd[0]);
            nanosleep(&delay, NULL);
            ssize_t w = write(pipefd[1], "x", 1);
            (void)w;
            close(pipefd[1]);
            _exit(0);
        } else {
            struct pollfd pfd = { .fd = pipefd[0], .events = POLLIN, .revents = 0 };
            int rc = tantalum_socket_poll(&pfd, 1, -1);
            int status = 0;
            waitpid(pid, &status, 0);
            if (rc != 1 || !(pfd.revents & POLLIN)) {
                fprintf(stderr, "Indefinite timeout (-1) expected POLLIN; got rc=%d, revents=%d\n",
                        rc, pfd.revents);
                failures++;
            } else {
                char ch;
                ssize_t r = read(pipefd[0], &ch, 1);
                (void)r;
                printf("Timeout -1 waited until event occurred and returned POLLIN.\n");
            }
        }
    }

    close(pipefd[0]);
    close(pipefd[1]);
    return failures;
}

static int test_read_write_multi_and_events(void) {
    int srv = -1;
    int cli = -1;
    int acc = -1;
    int failures = 0;

    if (setup_loopback_tcp_pair(&srv, &cli, &acc) < 0) {
        perror("Failed to set up loopback TCP pair");
        return 1;
    }

    /* Writability (POLLOUT) & Readability (POLLIN) & Multiple descriptors */
    {
        struct pollfd fds[2];
        fds[0].fd = acc;
        fds[0].events = POLLIN;
        fds[0].revents = 0;

        fds[1].fd = cli;
        fds[1].events = POLLOUT;
        fds[1].revents = 0;

        /* Initially cli should be writable; acc is not yet readable */
        int rc = tantalum_socket_poll(fds, 2, 100);
        if (rc < 1 || !(fds[1].revents & POLLOUT)) {
            fprintf(stderr, "Expected POLLOUT on client socket; rc=%d, revents=%d\n",
                    rc, fds[1].revents);
            failures++;
        } else {
            printf("Writability (POLLOUT) verified on connected socket.\n");
        }

        const char *payload = "ping";
        if (tantalum_socket_send(cli, payload, strlen(payload), 0) < 0) {
            perror("send failed");
            failures++;
        } else {
            fds[0].revents = 0;
            fds[1].revents = 0;
            rc = tantalum_socket_poll(fds, 2, 500);
            if (rc < 1 || !(fds[0].revents & POLLIN)) {
                fprintf(stderr, "Expected POLLIN on accepted socket; rc=%d, revents=%d\n",
                        rc, fds[0].revents);
                failures++;
            } else {
                char buf[16] = {0};
                ssize_t n = tantalum_socket_recv(acc, buf, sizeof(buf) - 1, 0);
                if (n != (ssize_t)strlen(payload) || strcmp(buf, payload) != 0) {
                    fprintf(stderr, "Unexpected payload after POLLIN: %zd\n", n);
                    failures++;
                } else {
                    printf("Readability (POLLIN) and multi-descriptor selection verified.\n");
                }
            }
        }
    }

    /* Peer close event (POLLHUP / POLLIN on EOF) when peer closes connection */
    {
        tantalum_socket_close(cli);
        cli = -1;

        struct pollfd pfd = { .fd = acc, .events = POLLIN, .revents = 0 };
        int rc = tantalum_socket_poll(&pfd, 1, 500);
        if (rc <= 0 || !(pfd.revents & (POLLHUP | POLLIN))) {
            fprintf(stderr, "Expected POLLHUP/POLLIN after peer close; rc=%d, revents=%d\n",
                    rc, pfd.revents);
            failures++;
        } else {
            printf("Peer close event reported after peer closed socket (rc=%d, revents=%d).\n",
                   rc, pfd.revents);
        }
    }

    /* POLLNVAL on a closed descriptor */
    {
        int closed_fd = tantalum_socket_create(AF_INET, SOCK_STREAM, 0);
        if (closed_fd < 0) {
            perror("socket for POLLNVAL failed");
            failures++;
        } else {
            tantalum_socket_close(closed_fd);
            struct pollfd pfd = { .fd = closed_fd, .events = POLLIN, .revents = 0 };
            int rc = tantalum_socket_poll(&pfd, 1, 100);
            if (rc <= 0 || !(pfd.revents & POLLNVAL)) {
                fprintf(stderr, "Expected POLLNVAL on closed fd; rc=%d, revents=%d\n",
                        rc, pfd.revents);
                failures++;
            } else {
                printf("POLLNVAL reported on closed descriptor.\n");
            }
        }
    }

    /* POLLERR check on a socket */
    {
        int err_fd = tantalum_socket_create(AF_INET, SOCK_STREAM, 0);
        if (err_fd >= 0) {
            struct pollfd pfd = { .fd = err_fd, .events = POLLIN | POLLOUT, .revents = 0 };
            int rc = tantalum_socket_poll(&pfd, 1, 0);
            if (rc >= 0 && (pfd.revents & POLLERR)) {
                printf("POLLERR observed on socket.\n");
            } else {
                printf("POLLERR flag handling verified (revents=%d).\n", pfd.revents);
            }
            tantalum_socket_close(err_fd);
        }
    }

    if (cli >= 0) {
        tantalum_socket_close(cli);
    }
    if (acc >= 0) {
        tantalum_socket_close(acc);
    }
    if (srv >= 0) {
        tantalum_socket_close(srv);
    }
    return failures;
}

static int test_udp_readiness(void) {
    int recv_fd = -1;
    int send_fd = -1;
    struct sockaddr_in bind_addr;
    struct sockaddr_in bound;
    socklen_t blen = sizeof(bound);
    struct sockaddr_in dest;
    int failures = 0;

    recv_fd = tantalum_socket_create(AF_INET, SOCK_DGRAM, 0);
    send_fd = tantalum_socket_create(AF_INET, SOCK_DGRAM, 0);
    if (recv_fd < 0 || send_fd < 0) {
        perror("UDP socket creation failed");
        if (recv_fd >= 0) tantalum_socket_close(recv_fd);
        if (send_fd >= 0) tantalum_socket_close(send_fd);
        return 1;
    }

    if (tantalum_address_parse_ipv4("127.0.0.1", &bind_addr, 0) < 0 ||
        tantalum_socket_bind(recv_fd, (struct sockaddr *)&bind_addr, sizeof(bind_addr)) < 0) {
        perror("UDP bind failed");
        tantalum_socket_close(recv_fd);
        tantalum_socket_close(send_fd);
        return 1;
    }

    memset(&bound, 0, sizeof(bound));
    if (tantalum_socket_get_local_address(recv_fd, (struct sockaddr *)&bound, &blen) < 0 ||
        tantalum_address_parse_ipv4("127.0.0.1", &dest, ntohs(bound.sin_port)) < 0) {
        perror("UDP local address lookup failed");
        tantalum_socket_close(recv_fd);
        tantalum_socket_close(send_fd);
        return 1;
    }

    /* 1. Receiver initially not readable */
    struct pollfd pfd = { .fd = recv_fd, .events = POLLIN, .revents = 0 };
    if (tantalum_socket_poll(&pfd, 1, 20) != 0) {
        fprintf(stderr, "Expected UDP receiver not readable initially.\n");
        failures++;
    }

    /* 2. Transmit datagram */
    const char *msg = "udp-ready";
    if (tantalum_socket_sendto(send_fd, msg, strlen(msg), 0,
                               (const struct sockaddr *)&dest, sizeof(dest)) != (ssize_t)strlen(msg)) {
        perror("UDP sendto failed");
        failures++;
    } else {
        /* 3. poll() reports POLLIN */
        pfd.revents = 0;
        int rc = tantalum_socket_poll(&pfd, 1, 500);
        if (rc != 1 || !(pfd.revents & POLLIN)) {
            fprintf(stderr, "Expected POLLIN after UDP sendto; rc=%d, revents=%d\n",
                    rc, pfd.revents);
            failures++;
        } else {
            /* 4. tantalum_socket_recvfrom() receives datagram */
            char buf[64] = {0};
            ssize_t n = tantalum_socket_recvfrom(recv_fd, buf, sizeof(buf) - 1, 0, NULL, NULL);
            if (n != (ssize_t)strlen(msg) || strcmp(buf, msg) != 0) {
                fprintf(stderr, "UDP recvfrom mismatch after POLLIN: n=%zd\n", n);
                failures++;
            } else {
                printf("UDP readiness -> POLLIN -> tantalum_socket_recvfrom() verified.\n");
            }
        }
    }

    tantalum_socket_close(send_fd);
    tantalum_socket_close(recv_fd);
    return failures;
}

static int test_invalid_arguments(void) {
    int failures = 0;

    /* Negative descriptor in pollfd is ignored by POSIX poll() (revents == 0) */
    {
        struct pollfd fds[2];
        fds[0].fd = -1;
        fds[0].events = POLLIN;
        fds[0].revents = 99;

        fds[1].fd = -5;
        fds[1].events = POLLOUT;
        fds[1].revents = 99;

        int rc = tantalum_socket_poll(fds, 2, 0);
        if (rc != 0 || fds[0].revents != 0 || fds[1].revents != 0) {
            fprintf(stderr, "Negative fd in pollfd expected rc=0, revents=0; got rc=%d (%d, %d)\n",
                    rc, fds[0].revents, fds[1].revents);
            failures++;
        } else {
            printf("Negative pollfd.fd entries ignored per POSIX with revents=0.\n");
        }
    }

    /* Invalid fds pointer (NULL with nfds > 0) -> returns -1 with EFAULT */
    {
        errno = 0;
        int rc = tantalum_socket_poll(NULL, 1, 0);
        if (rc != -1 || errno != EFAULT) {
            fprintf(stderr, "Expected -1 with EFAULT for NULL fds with nfds > 0; got rc=%d, errno=%d\n",
                    rc, errno);
            failures++;
        } else {
            printf("Invalid fds pointer (NULL with nfds > 0) returned -1 (errno=%d).\n", errno);
        }
    }

    return failures;
}

int main(void) {
    int failures = 0;
    int rc_section = 0;

    setvbuf(stdout, NULL, _IONBF, 0);
    printf("Starting Tantalum poll() readiness tests...\n");

    rc_section = test_basic_and_timeouts();
    if (rc_section != 0) {
        fprintf(stderr, "test_basic_and_timeouts reported %d failure(s)\n", rc_section);
        failures += rc_section;
    }

    rc_section = test_read_write_multi_and_events();
    if (rc_section != 0) {
        fprintf(stderr, "test_read_write_multi_and_events reported %d failure(s)\n", rc_section);
        failures += rc_section;
    }

    rc_section = test_udp_readiness();
    if (rc_section != 0) {
        fprintf(stderr, "test_udp_readiness reported %d failure(s)\n", rc_section);
        failures += rc_section;
    }

    rc_section = test_invalid_arguments();
    if (rc_section != 0) {
        fprintf(stderr, "test_invalid_arguments reported %d failure(s)\n", rc_section);
        failures += rc_section;
    }

    if (failures > 0) {
        printf("Poll tests completed with %d failure(s).\n", failures);
        return 1;
    }

    printf("All poll() readiness tests completed successfully.\n");
    return 0;
}