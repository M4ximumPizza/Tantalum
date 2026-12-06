#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <errno.h>
#include "tantalum/socket.h"
#include "tantalum/address.h"

int main(void) {
    int failures = 0;
    int fd_v4 = -1, fd_v4_dup = -1;
    int fd_v6 = -1;
    struct sockaddr_in addr_v4;
    struct sockaddr_in6 addr_v6;
    int reuse = 1;
    int ipv4_bound = 0;

    printf("Starting Tantalum socket bind and listen tests...\n");

    /* 1. Create an IPv4 TCP socket */
    fd_v4 = tantalum_socket_create(AF_INET, SOCK_STREAM, 0);
    if (fd_v4 < 0) {
        perror("Failed to create IPv4 socket");
        return 1;
    }

    /* Enable SO_REUSEADDR with strict error checking */
    if (tantalum_socket_set_option(fd_v4, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0) {
        perror("Failed to enable SO_REUSEADDR");
        tantalum_socket_close(fd_v4);
        return 1;
    }

    if (tantalum_address_parse_ipv4("127.0.0.1", &addr_v4, 8080) < 0) {
        perror("Failed to parse IPv4 address");
        tantalum_socket_close(fd_v4);
        return 1;
    }

    if (tantalum_socket_bind(fd_v4, (struct sockaddr *)&addr_v4, sizeof(addr_v4)) < 0) {
        perror("Failed to bind IPv4 socket");
        failures++;
    } else {
        printf("Successfully bound IPv4 socket to 127.0.0.1:8080\n");
        ipv4_bound = 1;

        if (tantalum_socket_listen(fd_v4, SOMAXCONN) < 0) {
            perror("Failed to listen on IPv4 socket");
            failures++;
        } else {
            printf("Successfully listening on IPv4 socket with backlog SOMAXCONN.\n");
        }
    }

    /* Test duplicate bind behavior if initial bind succeeded */
    if (ipv4_bound) {
        fd_v4_dup = tantalum_socket_create(AF_INET, SOCK_STREAM, 0);
        if (fd_v4_dup < 0) {
            perror("Failed to create duplicate IPv4 test socket");
            failures++;
        } else {
            int bind_result = tantalum_socket_bind(fd_v4_dup, (struct sockaddr *)&addr_v4, sizeof(addr_v4));
            if (bind_result == 0) {
                fprintf(stderr, "ERROR: Duplicate bind unexpectedly succeeded.\n");
                failures++;
            } else if (errno == EADDRINUSE) {
                printf("Successfully verified EADDRINUSE on conflicting bind.\n");
            } else {
                perror("Duplicate bind failed with unexpected error");
                failures++;
            }
            tantalum_socket_close(fd_v4_dup);
        }
    }

    /* 2. Bind an IPv6 TCP socket to [::1]:8080 */
    fd_v6 = tantalum_socket_create(AF_INET6, SOCK_STREAM, 0);
    if (fd_v6 < 0) {
        perror("Failed to create IPv6 socket");
        failures++;
    } else {
        if (tantalum_address_parse_ipv6("::1", &addr_v6, 8080) < 0) {
            perror("Failed to parse IPv6 address");
            failures++;
        } else {
            if (tantalum_socket_bind(fd_v6, (struct sockaddr *)&addr_v6, sizeof(addr_v6)) < 0) {
                perror("Failed to bind IPv6 socket");
                failures++;
            } else {
                printf("Successfully bound IPv6 socket to [::1]:8080\n");

                if (tantalum_socket_listen(fd_v6, SOMAXCONN) < 0) {
                    perror("Failed to listen on IPv6 socket");
                    failures++;
                } else {
                    printf("Successfully listening on IPv6 socket.\n");
                }
            }
        }
        tantalum_socket_close(fd_v6);
    }

    if (fd_v4 >= 0) {
        tantalum_socket_close(fd_v4);
    }

    if (failures > 0) {
        printf("Bind and listen tests completed with %d failure(s).\n", failures);
        return 1;
    }

    printf("All bind and listen tests completed successfully.\n");
    return 0;
}