#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <poll.h>
#include "tantalum/socket.h"
#include "tantalum/address.h"

#define TEST_PORT 9090

int main(void) {
    int server_fd, client_fd;
    struct sockaddr_in server_addr;
    struct sockaddr_in client_addr;
    socklen_t client_addr_len = sizeof(client_addr);
    int reuse = 1;
    pid_t pid;
    char client_ip[INET_ADDRSTRLEN];
    int failures = 0;

    printf("Starting Tantalum connection acceptance tests...\n");

    /* 1. Create IPv4 TCP server socket */
    server_fd = tantalum_socket_create(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("Failed to create server socket");
        return 1;
    }

    /* 2. Enable SO_REUSEADDR */
    if (tantalum_socket_set_option(server_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0) {
        perror("Failed to set SO_REUSEADDR");
        tantalum_socket_close(server_fd);
        return 1;
    }

    /* 3. Parse address 127.0.0.1:9090 */
    if (tantalum_address_parse_ipv4("127.0.0.1", &server_addr, TEST_PORT) < 0) {
        perror("Failed to parse server address");
        tantalum_socket_close(server_fd);
        return 1;
    }

    /* 4. Bind socket */
    if (tantalum_socket_bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("Failed to bind server socket");
        tantalum_socket_close(server_fd);
        return 1;
    }

    /* 5. Start listening */
    if (tantalum_socket_listen(server_fd, SOMAXCONN) < 0) {
        perror("Failed to listen on server socket");
        tantalum_socket_close(server_fd);
        return 1;
    }
    printf("Server listening on 127.0.0.1:%d\n", TEST_PORT);

    /* Fork an automated client process */
    pid = fork();
    if (pid < 0) {
        perror("Fork failed");
        tantalum_socket_close(server_fd);
        return 1;
    }

    if (pid == 0) {
        /* --- CHILD PROCESS: Client --- */
        int sock_client;
        struct sockaddr_in serv_addr;

        /* Close inherited listening server descriptor in the child */
        close(server_fd);

        sock_client = socket(AF_INET, SOCK_STREAM, 0);
        if (sock_client < 0) {
            perror("Client socket creation failed");
            exit(1);
        }

        if (tantalum_address_parse_ipv4("127.0.0.1", &serv_addr, TEST_PORT) < 0) {
            perror("Client address parse failed");
            close(sock_client);
            exit(1);
        }

        if (connect(sock_client, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
            perror("Client connect failed");
            close(sock_client);
            exit(1);
        }

        printf("Automated client successfully connected.\n");
        close(sock_client);
        exit(0);
    }

    /* --- PARENT PROCESS: Server --- */
    /* Use poll() with a 5000ms timeout to prevent indefinite blocking */
    struct pollfd pfd = {
        .fd = server_fd,
        .events = POLLIN
    };

    int poll_result = poll(&pfd, 1, 5000);
    if (poll_result <= 0) {
        fprintf(stderr, "Timed out waiting for client connection.\n");
        failures++;
    } else if (!(pfd.revents & POLLIN)) {
        fprintf(stderr, "Poll returned without POLLIN event.\n");
        failures++;
    } else {
        /* 6. Call tantalum_socket_accept() */
        client_fd = tantalum_socket_accept(server_fd, (struct sockaddr *)&client_addr, &client_addr_len);
        if (client_fd < 0) {
            perror("Failed to accept client connection");
            failures++;
        } else {
            /* 7 & 8. Retrieve and print client IP address and port */
            if (!inet_ntop(AF_INET, &(client_addr.sin_addr), client_ip, sizeof(client_ip))) {
                perror("inet_ntop failed on accepted client address");
                failures++;
            } else {
                printf("Accepted connection from client IP: %s, Port: %u\n",
                       client_ip, ntohs(client_addr.sin_port));
            }

            /* 9. Close accepted socket */
            if (tantalum_socket_close(client_fd) < 0) {
                perror("Failed to close accepted client socket");
                failures++;
            } else {
                printf("Accepted client socket closed successfully.\n");
            }
        }
    }

    /* 10. Close listening server socket */
    if (tantalum_socket_close(server_fd) < 0) {
        perror("Failed to close listening server socket");
        failures++;
    } else {
        printf("Listening server socket closed successfully.\n");
    }

    /* Reap child process */
    int status;
    waitpid(pid, &status, 0);
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        fprintf(stderr, "Client process exited with errors.\n");
        failures++;
    }

    if (failures > 0) {
        printf("Connection acceptance tests completed with %d failure(s).\n", failures);
        return 1;
    }

    printf("All connection acceptance tests completed successfully.\n");
    return 0;
}