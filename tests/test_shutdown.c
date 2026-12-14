#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <netinet/in.h>
#include <poll.h>
#include "tantalum/socket.h"
#include "tantalum/address.h"

#define TEST_PORT 9091

int main(void) {
    int server_fd = -1;
    int client_fd = -1;
    struct sockaddr_in server_addr;
    struct sockaddr_in client_addr;
    socklen_t client_addr_len = sizeof(client_addr);
    int reuse = 1;
    pid_t pid;
    int failures = 0;

    printf("Starting Tantalum socket shutdown (half-close) test...\n");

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

    if (tantalum_address_parse_ipv4("127.0.0.1", &server_addr, TEST_PORT) < 0) {
        perror("Failed to parse server address");
        tantalum_socket_close(server_fd);
        return 1;
    }

    if (tantalum_socket_bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("Failed to bind server socket");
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
        /* --- CHILD PROCESS: Client performing half-close with SHUT_WR --- */
        int sock_client;
        struct sockaddr_in serv_addr;
        const char *request = "half-close request";
        char reply[128];

        close(server_fd);

        sock_client = tantalum_socket_create(AF_INET, SOCK_STREAM, 0);
        if (sock_client < 0) {
            perror("Client socket creation failed");
            exit(1);
        }

        if (tantalum_address_parse_ipv4("127.0.0.1", &serv_addr, TEST_PORT) < 0) {
            perror("Client address parse failed");
            tantalum_socket_close(sock_client);
            exit(1);
        }

        if (tantalum_socket_connect(sock_client, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
            perror("Client connect failed");
            tantalum_socket_close(sock_client);
            exit(1);
        }

        if (tantalum_socket_send(sock_client, request, strlen(request), 0) < 0) {
            perror("Client send failed");
            tantalum_socket_close(sock_client);
            exit(1);
        }

        /* Disable further writes while keeping the receive half open */
        if (tantalum_socket_shutdown(sock_client, SHUT_WR) < 0) {
            perror("Client shutdown(SHUT_WR) failed");
            tantalum_socket_close(sock_client);
            exit(1);
        }

        memset(reply, 0, sizeof(reply));
        ssize_t n = tantalum_socket_recv(sock_client, reply, sizeof(reply) - 1, 0);
        if (n <= 0) {
            fprintf(stderr, "Client expected reply after SHUT_WR, got %zd\n", n);
            tantalum_socket_close(sock_client);
            exit(1);
        }

        printf("Client still received after SHUT_WR: %s\n", reply);
        tantalum_socket_close(sock_client);
        exit(0);
    }

    /* --- PARENT PROCESS: Server reading until EOF then replying --- */
    struct pollfd pfd = {
        .fd = server_fd,
        .events = POLLIN
    };

    if (poll(&pfd, 1, 5000) <= 0 || !(pfd.revents & POLLIN)) {
        fprintf(stderr, "Timed out waiting for client connection.\n");
        failures++;
    } else {
        client_fd = tantalum_socket_accept(server_fd, (struct sockaddr *)&client_addr, &client_addr_len);
        if (client_fd < 0) {
            perror("Failed to accept client connection");
            failures++;
        } else {
            char buf[128];
            size_t total = 0;
            int saw_eof = 0;

            while (total < sizeof(buf) - 1) {
                ssize_t r = tantalum_socket_recv(client_fd, buf + total, (sizeof(buf) - 1) - total, 0);
                if (r < 0) {
                    perror("Server recv failed");
                    failures++;
                    break;
                }
                if (r == 0) {
                    saw_eof = 1;
                    break;
                }
                total += (size_t)r;
            }

            buf[total] = '\0';
            printf("Server read %zu bytes (\"%s\"), saw_eof=%d\n", total, buf, saw_eof);

            if (!saw_eof || total == 0) {
                fprintf(stderr, "Expected client data followed by EOF from SHUT_WR.\n");
                failures++;
            } else {
                const char *response = "ack after half-close";
                if (tantalum_socket_send(client_fd, response, strlen(response), 0) < 0) {
                    perror("Server send failed");
                    failures++;
                }
            }

            if (tantalum_socket_close(client_fd) < 0) {
                perror("Failed to close client socket");
                failures++;
            }
        }
    }

    if (tantalum_socket_close(server_fd) < 0) {
        perror("Failed to close server socket");
        failures++;
    }

    int status;
    waitpid(pid, &status, 0);
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        fprintf(stderr, "Client process exited with errors.\n");
        failures++;
    }

    if (failures > 0) {
        printf("Shutdown test completed with %d failure(s).\n", failures);
        return 1;
    }

    printf("Shutdown test completed successfully.\n");
    return 0;
}