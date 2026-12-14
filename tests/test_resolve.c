#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <netdb.h>
#include <arpa/inet.h>
#include "tantalum/address.h"

static int count_results(const struct addrinfo *list) {
    int count = 0;
    for (const struct addrinfo *cur = list; cur != NULL; cur = cur->ai_next) {
        count++;
    }
    return count;
}

int main(void) {
    int failures = 0;
    struct addrinfo hints;
    struct addrinfo *res = NULL;
    int status;

    printf("Starting Tantalum address resolution tests...\n");

    /* 1. IPv4 TCP resolution with numeric port string */
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;

    status = tantalum_address_resolve("127.0.0.1", "8080", &hints, &res);
    if (status != 0) {
        fprintf(stderr, "IPv4 TCP resolve failed: %s\n", gai_strerror(status));
        failures++;
    } else {
        int count = count_results(res);
        char ip_buf[INET_ADDRSTRLEN] = {0};
        struct sockaddr_in *sin = (struct sockaddr_in *)res->ai_addr;

        inet_ntop(AF_INET, &sin->sin_addr, ip_buf, sizeof(ip_buf));
        printf("IPv4 TCP resolved (%d entries), first=%s:%u\n",
               count, ip_buf, ntohs(sin->sin_port));

        if (count < 1 || strcmp(ip_buf, "127.0.0.1") != 0 || ntohs(sin->sin_port) != 8080) {
            fprintf(stderr, "Unexpected IPv4 TCP resolution result.\n");
            failures++;
        }
        tantalum_address_free(res);
        res = NULL;
    }

    /* 2. IPv6 UDP resolution with numeric port string */
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET6;
    hints.ai_socktype = SOCK_DGRAM;
    hints.ai_protocol = IPPROTO_UDP;

    status = tantalum_address_resolve("::1", "5353", &hints, &res);
    if (status != 0) {
        fprintf(stderr, "IPv6 UDP resolve failed: %s\n", gai_strerror(status));
        failures++;
    } else {
        int count = count_results(res);
        char ip_buf[INET6_ADDRSTRLEN] = {0};
        struct sockaddr_in6 *sin6 = (struct sockaddr_in6 *)res->ai_addr;

        inet_ntop(AF_INET6, &sin6->sin6_addr, ip_buf, sizeof(ip_buf));
        printf("IPv6 UDP resolved (%d entries), first=[%s]:%u\n",
               count, ip_buf, ntohs(sin6->sin6_port));

        if (count < 1 || res->ai_socktype != SOCK_DGRAM || ntohs(sin6->sin6_port) != 5353) {
            fprintf(stderr, "Unexpected IPv6 UDP resolution result.\n");
            failures++;
        }
        tantalum_address_free(res);
        res = NULL;
    }

    /* 3. Unspecified family (AF_UNSPEC) returning one or more entries */
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    status = tantalum_address_resolve("localhost", "80", &hints, &res);
    if (status != 0) {
        fprintf(stderr, "localhost resolve failed: %s\n", gai_strerror(status));
        failures++;
    } else {
        int count = count_results(res);
        printf("localhost TCP resolved across %d addrinfo node(s).\n", count);
        if (count < 1) {
            fprintf(stderr, "Expected at least one addrinfo entry for localhost.\n");
            failures++;
        }
        tantalum_address_free(res);
        res = NULL;
    }

    /* 4. Native non-zero error code on invalid service/node */
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    status = tantalum_address_resolve("127.0.0.1", "not-a-valid-service-999999", &hints, &res);
    if (status == 0) {
        fprintf(stderr, "Expected non-zero error code for invalid service.\n");
        tantalum_address_free(res);
        failures++;
    } else {
        printf("Received expected getaddrinfo error (%d): %s\n", status, gai_strerror(status));
    }

    if (failures > 0) {
        printf("Address resolution tests completed with %d failure(s).\n", failures);
        return 1;
    }

    printf("All address resolution tests completed successfully.\n");
    return 0;
}