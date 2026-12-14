#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include "tantalum/address.h"
#include <string.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <errno.h>

int tantalum_address_parse_ipv4(
    const char *ip,
    struct sockaddr_in *address,
    uint16_t port
) {
    if (!ip || !address) {
        errno = EINVAL;
        return -1;
    }

    struct sockaddr_in temp;
    memset(&temp, 0, sizeof(struct sockaddr_in));
    temp.sin_family = AF_INET;
    temp.sin_port = htons(port);

    int result = inet_pton(AF_INET, ip, &(temp.sin_addr));
    if (result == 0) {
        errno = EINVAL;
        return -1;
    }
    if (result < 0) {
        return -1;
    }

    memcpy(address, &temp, sizeof(struct sockaddr_in));
    return 0;
}

int tantalum_address_parse_ipv6(
    const char *ip,
    struct sockaddr_in6 *address,
    uint16_t port
) {
    if (!ip || !address) {
        errno = EINVAL;
        return -1;
    }

    struct sockaddr_in6 temp;
    memset(&temp, 0, sizeof(struct sockaddr_in6));
    temp.sin6_family = AF_INET6;
    temp.sin6_port = htons(port);

    int result = inet_pton(AF_INET6, ip, &(temp.sin6_addr));
    if (result == 0) {
        errno = EINVAL;
        return -1;
    }
    if (result < 0) {
        return -1;
    }

    memcpy(address, &temp, sizeof(struct sockaddr_in6));
    return 0;
}

int tantalum_address_resolve(
    const char *node,
    const char *service,
    const struct addrinfo *hints,
    struct addrinfo **result
) {
    return getaddrinfo(node, service, hints, result);
}

void tantalum_address_free(struct addrinfo *result) {
    freeaddrinfo(result);
}