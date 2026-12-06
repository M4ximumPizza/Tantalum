#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <netinet/in.h>
#include <errno.h>
#include "tantalum/socket.h"
#include "tantalum/address.h"

#ifndef MSG_NOSIGNAL
#error "This test requires MSG_NOSIGNAL or a platform-specific SIGPIPE suppression mechanism."
#endif

/* Test-side helper using MSG_NOSIGNAL to prevent SIGPIPE */
static ssize_t test_send_all(int fd, const void *buf, size_t len) {
    size_t total_sent = 0;
    const char *ptr = buf;
    while (total_sent < len) {
        ssize_t n = tantalum_socket_send(fd, ptr + total_sent, len - total_sent, MSG_NOSIGNAL);
        if (n < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        if (n == 0) break;
        total_sent += n;
    }
    return total_sent;
}

/* Test-side helper to ensure complete reception of expected bytes */
static ssize_t test_recv_all(int fd, void *buf, size_t len) {
    size_t total_recv = 0;
    char *ptr = buf;
    while (total_recv < len) {
        ssize_t n = tantalum_socket_recv(fd, ptr + total_recv, len - total_recv, 0);
        if (n < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        if (n == 0) {
            break; /* Orderly peer close */
        }
        total_recv += n;
    }
    return total_recv;
}

int main(void) {
    int server_fd, accepted_fd, client_fd;
    struct sockaddr_in server_addr;
    socklen_t addr_len = sizeof(server_addr);
    int reuse = 1;
    pid_t pid;
    int failures = 0;

    const unsigned char binary_payload[] = {0x00, 0x01, 0x02, 0xFF, 'T', 'a', 'n', 't', 'a', 'l', 'u', 'm', 0x00};
    size_t payload_len = sizeof(binary_payload);
    unsigned char recv_buf[32];

    printf("Starting Tantalum transmission tests...\n");

    server_fd = tantalum_socket_create(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("Failed to create server socket");
        return 1;
    }

    if (tantalum_socket_set_option(server_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0) {
        perror("Failed to set SO_REUSEADDR");
        tantalum_socket_close(server_fd);
        return 1;
    }

    if (tantalum_address_parse_ipv4("127.0.0.1", &server_addr, 0) < 0) {
        perror("Failed to parse server address");
        tantalum_socket_close(server_fd);
        return 1;
    }

    if (tantalum_socket_bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("Failed to bind server socket");
        tantalum_socket_close(server_fd);
        return 1;
    }

    if (getsockname(server_fd, (struct sockaddr *)&server_addr, &addr_len) < 0) {
        perror("getsockname failed");
        tantalum_socket_close(server_fd);
        return 1;
    }

    if (tantalum_socket_listen(server_fd, SOMAXCONN) < 0) {
        perror("Failed to listen on server socket");
        tantalum_socket_close(server_fd);
        return 1;
    }

    pid = fork();
    if (pid < 0) {
        perror("Fork failed");
        tantalum_socket_close(server_fd);
        return 1;
    }

    if (pid == 0) {
        /* --- CHILD: Client --- */
        struct sockaddr_in serv_addr;
        close(server_fd);

        client_fd = tantalum_socket_create(AF_INET, SOCK_STREAM, 0);
        if (client_fd < 0) {
            perror("Client socket creation failed");
            exit(1);
        }

        if (tantalum_address_parse_ipv4("127.0.0.1", &serv_addr, ntohs(server_addr.sin_port)) < 0) {
            perror("Client address parse failed");
            tantalum_socket_close(client_fd);
            exit(1);
        }

        if (tantalum_socket_connect(client_fd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
            perror("Client connect failed");
            tantalum_socket_close(client_fd);
            exit(1);
        }

        ssize_t n_sent = test_send_all(client_fd, binary_payload, payload_len);
        if (n_sent < 0) {
            perror("Client send failed");
            tantalum_socket_close(client_fd);
            exit(1);
        } else if (n_sent != (ssize_t)payload_len) {
            fprintf(stderr, "Client incomplete transmission: sent %zd of %zu bytes.\n", n_sent, payload_len);
            tantalum_socket_close(client_fd);
            exit(1);
        }

        ssize_t n_recv = test_recv_all(client_fd, recv_buf, payload_len);
        if (n_recv < 0) {
            perror("Client recv failed");
            tantalum_socket_close(client_fd);
            exit(1);
        } else if (n_recv != (ssize_t)payload_len) {
            fprintf(stderr, "Client incomplete reception: received %zd of %zu bytes.\n", n_recv, payload_len);
            tantalum_socket_close(client_fd);
            exit(1);
        }

        if (memcmp(binary_payload, recv_buf, payload_len) != 0) {
            fprintf(stderr, "Binary round-trip payload mismatch.\n");
            tantalum_socket_close(client_fd);
            exit(1);
        }

        printf("Client successfully verified binary transmission and echo.\n");

        tantalum_socket_close(client_fd);
        exit(0);
    }

    /* --- PARENT: Server --- */
    accepted_fd = tantalum_socket_accept(server_fd, NULL, NULL);
    if (accepted_fd < 0) {
        perror("Server accept failed");
        failures++;
    } else {
        unsigned char srv_buf[32];
        ssize_t n = test_recv_all(accepted_fd, srv_buf, payload_len);
        if (n < 0) {
            perror("Server recv failed");
            failures++;
        } else if (n != (ssize_t)payload_len) {
            fprintf(stderr, "Server incomplete reception: received %zd of %zu bytes.\n", n, payload_len);
            failures++;
        } else {
            ssize_t n_echo = test_send_all(accepted_fd, srv_buf, n);
            if (n_echo < 0) {
                perror("Server echo send failed");
                failures++;
            } else if (n_echo != n) {
                fprintf(stderr, "Server incomplete echo transmission: sent %zd of %zd bytes.\n", n_echo, n);
                failures++;
            }
        }

        /* Verify EOF with EINTR retry handling */
        ssize_t eof_check;
        do {
            eof_check = tantalum_socket_recv(accepted_fd, srv_buf, sizeof(srv_buf), 0);
        } while (eof_check < 0 && errno == EINTR);

        if (eof_check != 0) {
            if (eof_check < 0) {
                perror("EOF verification failed");
            } else {
                fprintf(stderr, "Expected EOF, received unexpected data (%zd bytes).\n", eof_check);
            }
            failures++;
        } else {
            printf("Successfully verified orderly peer close (EOF).\n");
        }

        tantalum_socket_close(accepted_fd);
    }

    tantalum_socket_close(server_fd);

    int status;
    if (waitpid(pid, &status, 0) < 0) {
        perror("waitpid failed");
        failures++;
    } else if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        fprintf(stderr, "Client process failed.\n");
        failures++;
    }

    /* Test Invalid Descriptor (EBADF) on send/recv */
    errno = 0;
    if (tantalum_socket_send(-1, binary_payload, 4, 0) != -1 || errno != EBADF) {
        perror("Expected EBADF for invalid send descriptor");
        failures++;
    } else {
        printf("Successfully verified EBADF on invalid send descriptor.\n");
    }

    errno = 0;
    if (tantalum_socket_recv(-1, recv_buf, 4, 0) != -1 || errno != EBADF) {
        perror("Expected EBADF for invalid recv descriptor");
        failures++;
    } else {
        printf("Successfully verified EBADF on invalid recv descriptor.\n");
    }

    if (failures > 0) {
        printf("Transmission tests completed with %d failure(s).\n", failures);
        return 1;
    }

    printf("All transmission tests completed successfully.\n");
    return 0;
}