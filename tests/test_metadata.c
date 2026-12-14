#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <poll.h>
#include "tantalum/socket.h"
#include "tantalum/address.h"

#define TEST_PORT_V4 9092
#define TEST_PORT_V6 9093

static int run_ipv4_metadata_test(void) {
    int server_fd = -1;
    int client_accepted_fd = -1;
    struct sockaddr_in server_addr;
    struct sockaddr_in local_addr;
    struct sockaddr_in peer_addr;
    socklen_t addr_len;
    int reuse = 1;
    pid_t pid;
    int failures = 0;

    server_fd = tantalum_socket_create(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("IPv4 server socket failed");
        return 1;
    }

    if (tantalum_socket_set_option(server_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0) {
        perror("IPv4 SO_REUSEADDR failed");
        tantalum_socket_close(server_fd);
        return 1;
    }

    if (tantalum_address_parse_ipv4("127.0.0.1", &server_addr, TEST_PORT_V4) < 0) {
        perror("IPv4 parse failed");
        tantalum_socket_close(server_fd);
        return 1;
    }

    if (tantalum_socket_bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("IPv4 bind failed");
        tantalum_socket_close(server_fd);
        return 1;
    }

    memset(&local_addr, 0, sizeof(local_addr));
    addr_len = sizeof(local_addr);
    if (tantalum_socket_get_local_address(server_fd, (struct sockaddr *)&local_addr, &addr_len) < 0) {
        perror("IPv4 get_local_address failed");
        tantalum_socket_close(server_fd);
        return 1;
    }
    if (local_addr.sin_family != AF_INET || ntohs(local_addr.sin_port) != TEST_PORT_V4) {
        fprintf(stderr, "IPv4 local address mismatch: port=%u\n", ntohs(local_addr.sin_port));
        failures++;
    } else {
        char ip_buf[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &local_addr.sin_addr, ip_buf, sizeof(ip_buf));
        printf("IPv4 local bound address: %s:%u\n", ip_buf, ntohs(local_addr.sin_port));
    }

    if (tantalum_socket_listen(server_fd, SOMAXCONN) < 0) {
        perror("IPv4 listen failed");
        tantalum_socket_close(server_fd);
        return 1;
    }

    pid = fork();
    if (pid < 0) {
        perror("fork failed");
        tantalum_socket_close(server_fd);
        return 1;
    }

    if (pid == 0) {
        int sock_client = tantalum_socket_create(AF_INET, SOCK_STREAM, 0);
        struct sockaddr_in serv_addr;
        struct sockaddr_in client_local;
        struct sockaddr_in client_peer;
        socklen_t len;

        close(server_fd);
        if (sock_client < 0) {
            perror("IPv4 client socket failed");
            exit(1);
        }

        if (tantalum_address_parse_ipv4("127.0.0.1", &serv_addr, TEST_PORT_V4) < 0) {
            perror("IPv4 client parse failed");
            tantalum_socket_close(sock_client);
            exit(1);
        }

        if (tantalum_socket_connect(sock_client, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
            perror("IPv4 client connect failed");
            tantalum_socket_close(sock_client);
            exit(1);
        }

        memset(&client_local, 0, sizeof(client_local));
        len = sizeof(client_local);
        if (tantalum_socket_get_local_address(sock_client, (struct sockaddr *)&client_local, &len) < 0) {
            perror("IPv4 client get_local_address failed");
            tantalum_socket_close(sock_client);
            exit(1);
        }

        memset(&client_peer, 0, sizeof(client_peer));
        len = sizeof(client_peer);
        if (tantalum_socket_get_peer_address(sock_client, (struct sockaddr *)&client_peer, &len) < 0) {
            perror("IPv4 client get_peer_address failed");
            tantalum_socket_close(sock_client);
            exit(1);
        }

        if (ntohs(client_peer.sin_port) != TEST_PORT_V4 || ntohs(client_local.sin_port) == 0) {
            fprintf(stderr, "IPv4 client endpoint ports unexpected: local=%u peer=%u\n",
                    ntohs(client_local.sin_port), ntohs(client_peer.sin_port));
            tantalum_socket_close(sock_client);
            exit(1);
        }

        printf("IPv4 client endpoints verified: local_port=%u, peer_port=%u\n",
               ntohs(client_local.sin_port), ntohs(client_peer.sin_port));

        tantalum_socket_close(sock_client);
        exit(0);
    }

    struct pollfd pfd = { .fd = server_fd, .events = POLLIN };
    if (poll(&pfd, 1, 5000) <= 0 || !(pfd.revents & POLLIN)) {
        fprintf(stderr, "Timed out waiting for IPv4 client.\n");
        failures++;
    } else {
        client_accepted_fd = tantalum_socket_accept(server_fd, NULL, NULL);
        if (client_accepted_fd < 0) {
            perror("IPv4 accept failed");
            failures++;
        } else {
            memset(&peer_addr, 0, sizeof(peer_addr));
            addr_len = sizeof(peer_addr);
            if (tantalum_socket_get_peer_address(client_accepted_fd, (struct sockaddr *)&peer_addr, &addr_len) < 0) {
                perror("IPv4 server get_peer_address failed");
                failures++;
            } else {
                char peer_ip[INET_ADDRSTRLEN];
                inet_ntop(AF_INET, &peer_addr.sin_addr, peer_ip, sizeof(peer_ip));
                printf("IPv4 server observed peer: %s:%u\n", peer_ip, ntohs(peer_addr.sin_port));
            }
            tantalum_socket_close(client_accepted_fd);
        }
    }

    tantalum_socket_close(server_fd);

    int status;
    waitpid(pid, &status, 0);
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        failures++;
    }

    return failures;
}

static int run_ipv6_metadata_test(void) {
    int server_fd = -1;
    int client_accepted_fd = -1;
    struct sockaddr_in6 server_addr;
    struct sockaddr_in6 local_addr;
    struct sockaddr_in6 peer_addr;
    socklen_t addr_len;
    int reuse = 1;
    pid_t pid;
    int failures = 0;

    server_fd = tantalum_socket_create(AF_INET6, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("IPv6 server socket failed");
        return 1;
    }

    if (tantalum_socket_set_option(server_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0) {
        perror("IPv6 SO_REUSEADDR failed");
        tantalum_socket_close(server_fd);
        return 1;
    }

    if (tantalum_address_parse_ipv6("::1", &server_addr, TEST_PORT_V6) < 0) {
        perror("IPv6 parse failed");
        tantalum_socket_close(server_fd);
        return 1;
    }

    if (tantalum_socket_bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("IPv6 bind failed");
        tantalum_socket_close(server_fd);
        return 1;
    }

    memset(&local_addr, 0, sizeof(local_addr));
    addr_len = sizeof(local_addr);
    if (tantalum_socket_get_local_address(server_fd, (struct sockaddr *)&local_addr, &addr_len) < 0) {
        perror("IPv6 get_local_address failed");
        tantalum_socket_close(server_fd);
        return 1;
    }
    if (local_addr.sin6_family != AF_INET6 || ntohs(local_addr.sin6_port) != TEST_PORT_V6) {
        fprintf(stderr, "IPv6 local address mismatch: port=%u\n", ntohs(local_addr.sin6_port));
        failures++;
    } else {
        char ip_buf[INET6_ADDRSTRLEN];
        inet_ntop(AF_INET6, &local_addr.sin6_addr, ip_buf, sizeof(ip_buf));
        printf("IPv6 local bound address: [%s]:%u\n", ip_buf, ntohs(local_addr.sin6_port));
    }

    if (tantalum_socket_listen(server_fd, SOMAXCONN) < 0) {
        perror("IPv6 listen failed");
        tantalum_socket_close(server_fd);
        return 1;
    }

    pid = fork();
    if (pid < 0) {
        perror("fork failed");
        tantalum_socket_close(server_fd);
        return 1;
    }

    if (pid == 0) {
        int sock_client = tantalum_socket_create(AF_INET6, SOCK_STREAM, 0);
        struct sockaddr_in6 serv_addr;
        struct sockaddr_in6 client_peer;
        socklen_t len;

        close(server_fd);
        if (sock_client < 0) {
            perror("IPv6 client socket failed");
            exit(1);
        }

        if (tantalum_address_parse_ipv6("::1", &serv_addr, TEST_PORT_V6) < 0) {
            perror("IPv6 client parse failed");
            tantalum_socket_close(sock_client);
            exit(1);
        }

        if (tantalum_socket_connect(sock_client, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
            perror("IPv6 client connect failed");
            tantalum_socket_close(sock_client);
            exit(1);
        }

        memset(&client_peer, 0, sizeof(client_peer));
        len = sizeof(client_peer);
        if (tantalum_socket_get_peer_address(sock_client, (struct sockaddr *)&client_peer, &len) < 0) {
            perror("IPv6 client get_peer_address failed");
            tantalum_socket_close(sock_client);
            exit(1);
        }

        char peer_ip[INET6_ADDRSTRLEN];
        inet_ntop(AF_INET6, &client_peer.sin6_addr, peer_ip, sizeof(peer_ip));
        printf("IPv6 client observed peer: [%s]:%u\n", peer_ip, ntohs(client_peer.sin6_port));

        tantalum_socket_close(sock_client);
        exit(0);
    }

    struct pollfd pfd = { .fd = server_fd, .events = POLLIN };
    if (poll(&pfd, 1, 5000) <= 0 || !(pfd.revents & POLLIN)) {
        fprintf(stderr, "Timed out waiting for IPv6 client.\n");
        failures++;
    } else {
        client_accepted_fd = tantalum_socket_accept(server_fd, NULL, NULL);
        if (client_accepted_fd < 0) {
            perror("IPv6 accept failed");
            failures++;
        } else {
            memset(&peer_addr, 0, sizeof(peer_addr));
            addr_len = sizeof(peer_addr);
            if (tantalum_socket_get_peer_address(client_accepted_fd, (struct sockaddr *)&peer_addr, &addr_len) < 0) {
                perror("IPv6 server get_peer_address failed");
                failures++;
            } else {
                char peer_ip[INET6_ADDRSTRLEN];
                inet_ntop(AF_INET6, &peer_addr.sin6_addr, peer_ip, sizeof(peer_ip));
                printf("IPv6 server observed peer: [%s]:%u\n", peer_ip, ntohs(peer_addr.sin6_port));
            }
            tantalum_socket_close(client_accepted_fd);
        }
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

    printf("Starting Tantalum socket metadata tests...\n");
    failures += run_ipv4_metadata_test();
    failures += run_ipv6_metadata_test();

    if (failures > 0) {
        printf("Socket metadata tests completed with %d failure(s).\n", failures);
        return 1;
    }

    printf("All socket metadata tests completed successfully.\n");
    return 0;
}