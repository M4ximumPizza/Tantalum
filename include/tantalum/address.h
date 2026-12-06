#ifndef TANTALUM_ADDRESS_H
#define TANTALUM_ADDRESS_H

#include <netinet/in.h>
#include <stdint.h>

/**
 * @brief Parse an IPv4 string representation and port into a sockaddr_in structure.
 * 
 * @param ip Null-terminated string representing an IPv4 address (e.g., "127.0.0.1").
 * @param address Pointer to a struct sockaddr_in to be populated.
 * @param port Port number in host byte order.
 * @return int Zero on success, or -1 on error (with errno set).
 */
int tantalum_address_parse_ipv4(
    const char *ip,
    struct sockaddr_in *address,
    uint16_t port
);

/**
 * @brief Parse an IPv6 string representation and port into a sockaddr_in6 structure.
 * 
 * @param ip Null-terminated string representing an IPv6 address (e.g., "::1").
 * @param address Pointer to a struct sockaddr_in6 to be populated.
 * @param port Port number in host byte order.
 * @return int Zero on success, or -1 on error (with errno set).
 */
int tantalum_address_parse_ipv6(
    const char *ip,
    struct sockaddr_in6 *address,
    uint16_t port
);

#endif /* TANTALUM_ADDRESS_H */