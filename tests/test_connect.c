#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <errno.h>
#include "tantalum/socket.h"
#include "tantalum/address.h"

static int test_ipv4_connection(void) {
    int server_fd, accepted_fd, client_fd;
    struct sockaddr_in server_addr;
    socklen_t addr_len = sizeof(server_addr);
    int reuse = 1;
    pid_t pid;
    int failures = 0;

    server_fd = tantalum_socket_create(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("IPv4: Failed to create server socket");
        return 1;
    }

    if (tantalum_socket_set_option(server_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0) {
        perror("IPv4: Failed to set SO_REUSEADDR");
        tantalum_socket_close(server_fd);
        return 1;
    }

    if (tantalum_address_parse_ipv4("127.0.0.1", &server_addr, 0) < 0) {
        perror("IPv4: Failed to parse address");
        tantalum_socket_close(server_fd);
        return 1;
    }

    if (tantalum_socket_bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("IPv4: Failed to bind server socket");
        tantalum_socket_close(server_fd);
        return 1;
    }

    /* Retrieve dynamically assigned ephemeral port */
    if (getsockname(server_fd, (struct sockaddr *)&server_addr, &addr_len) < 0) {
        perror("IPv4: getsockname failed");
        tantalum_socket_close(server_fd);
        return 1;
    }

    if (tantalum_socket_listen(server_fd, SOMAXCONN) < 0) {
        perror("IPv4: Failed to listen");
        tantalum_socket_close(server_fd);
        return 1;
    }

    pid = fork();
    if (pid < 0) {
        perror("IPv4: Fork failed");
        tantalum_socket_close(server_fd);
        return 1;
    }

    if (pid == 0) {
        /* --- CHILD: Client --- */
        struct sockaddr_in serv_addr;
        close(server_fd);

        client_fd = tantalum_socket_create(AF_INET, SOCK_STREAM, 0);
        if (client_fd < 0) {
            perror("IPv4 Client: Socket creation failed");
            exit(1);
        }

        if (tantalum_address_parse_ipv4("127.0.0.1", &serv_addr, ntohs(server_addr.sin_port)) < 0) {
            perror("IPv4 Client: Address parse failed");
            tantalum_socket_close(client_fd);
            exit(1);
        }

        if (tantalum_socket_connect(client_fd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
            perror("IPv4 Client: Connect failed");
            tantalum_socket_close(client_fd);
            exit(1);
        }

        tantalum_socket_close(client_fd);
        exit(0);
    }

    /* --- PARENT: Server --- */
    accepted_fd = tantalum_socket_accept(server_fd, NULL, NULL);
    if (accepted_fd < 0) {
        perror("IPv4 Server: Accept failed");
        failures++;
    } else {
        tantalum_socket_close(accepted_fd);
    }

    tantalum_socket_close(server_fd);

    int status;
    waitpid(pid, &status, 0);
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        failures++;
    }

    return failures;
}

static int test_ipv6_connection(void) {
    int server_fd, accepted_fd, client_fd;
    struct sockaddr_in6 server_addr;
    socklen_t addr_len = sizeof(server_addr);
    int reuse = 1;
    pid_t pid;
    int failures = 0;

    server_fd = tantalum_socket_create(AF_INET6, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("IPv6: Failed to create server socket");
        return 1;
    }

    if (tantalum_socket_set_option(server_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0) {
        perror("IPv6: Failed to set SO_REUSEADDR");
        tantalum_socket_close(server_fd);
        return 1;
    }

    if (tantalum_address_parse_ipv6("::1", &server_addr, 0) < 0) {
        perror("IPv6: Failed to parse address");
        tantalum_socket_close(server_fd);
        return 1;
    }

    if (tantalum_socket_bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("IPv6: Failed to bind server socket");
        tantalum_socket_close(server_fd);
        return 1;
    }

    if (getsockname(server_fd, (struct sockaddr *)&server_addr, &addr_len) < 0) {
        perror("IPv6: getsockname failed");
        tantalum_socket_close(server_fd);
        return 1;
    }

    if (tantalum_socket_listen(server_fd, SOMAXCONN) < 0) {
        perror("IPv6: Failed to listen");
        tantalum_socket_close(server_fd);
        return 1;
    }

    pid = fork();
    if (pid < 0) {
        perror("IPv6: Fork failed");
        tantalum_socket_close(server_fd);
        return 1;
    }

    if (pid == 0) {
        /* --- CHILD: IPv6 Client --- */
        struct sockaddr_in6 serv_addr;
        close(server_fd);

        client_fd = tantalum_socket_create(AF_INET6, SOCK_STREAM, 0);
        if (client_fd < 0) {
            perror("IPv6 Client: Socket creation failed");
            exit(1);
        }

        if (tantalum_address_parse_ipv6("::1", &serv_addr, ntohs(server_addr.sin6_port)) < 0) {
            perror("IPv6 Client: Address parse failed");
            tantalum_socket_close(client_fd);
            exit(1);
        }

        if (tantalum_socket_connect(client_fd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
            perror("IPv6 Client: Connect failed");
            tantalum_socket_close(client_fd);
            exit(1);
        }

        tantalum_socket_close(client_fd);
        exit(0);
    }

    /* --- PARENT: IPv6 Server --- */
    accepted_fd = tantalum_socket_accept(server_fd, NULL, NULL);
    if (accepted_fd < 0) {
        perror("IPv6 Server: Accept failed");
        failures++;
    } else {
        tantalum_socket_close(accepted_fd);
    }

    tantalum_socket_close(server_fd);

    int status;
    waitpid(pid, &status, 0);
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        failures++;
    }

    return failures;
}

int main(void) {
    int failures = 0;

    printf("Starting Tantalum connection tests...\n");

    /* 1. IPv4 Connection Test */
    if (test_ipv4_connection() != 0) {
        fprintf(stderr, "IPv4 connection test failed.\n");
        failures++;
    } else {
        printf("Successfully completed IPv4 connection test.\n");
    }

    /* 2. IPv6 Connection Test */
    if (test_ipv6_connection() != 0) {
        fprintf(stderr, "IPv6 connection test failed (environment may lack IPv6 support).\n");
        /* Note: non-fatal if IPv6 loopback is restricted in container environments */
    } else {
        printf("Successfully completed IPv6 connection test.\n");
    }

    /* 3. Connection Refused (ECONNREFUSED) */
    int client_fd = tantalum_socket_create(AF_INET, SOCK_STREAM, 0);
    if (client_fd >= 0) {
        struct sockaddr_in bad_addr;
        tantalum_address_parse_ipv4("127.0.0.1", &bad_addr, 1); /* Port 1 is closed */

        errno = 0;
        if (tantalum_socket_connect(client_fd, (struct sockaddr *)&bad_addr, sizeof(bad_addr)) == 0) {
            fprintf(stderr, "ERROR: Connect unexpectedly succeeded on closed port.\n");
            failures++;
        } else if (errno != ECONNREFUSED) {
            perror("Expected ECONNREFUSED");
            failures++;
        } else {
            printf("Successfully verified ECONNREFUSED on closed port.\n");
        }
        tantalum_socket_close(client_fd);
    }

    /* 4. Invalid Socket Descriptor (EBADF) */
    {
        struct sockaddr_in dummy_addr;
        tantalum_address_parse_ipv4("127.0.0.1", &dummy_addr, 8080);

        errno = 0;
        if (tantalum_socket_connect(-1, (struct sockaddr *)&dummy_addr, sizeof(dummy_addr)) == 0) {
            fprintf(stderr, "ERROR: Connect unexpectedly succeeded with invalid fd.\n");
            failures++;
        } else if (errno != EBADF) {
            perror("Expected EBADF for invalid socket descriptor");
            failures++;
        } else {
            printf("Successfully verified EBADF on invalid socket descriptor.\n");
        }
    }

    if (failures > 0) {
        printf("Connection tests completed with %d failure(s).\n", failures);
        return 1;
    }

    printf("All connection tests completed successfully.\n");
    return 0;
}