#ifndef TANTALUM_ADDRESS_H
#define TANTALUM_ADDRESS_H

#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include <netinet/in.h>
#include <netdb.h>
#include <netdb.h>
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

/**
 * @brief Resolve a hostname/address and service/port into socket address structures.
 * 
 * Thin wrapper around getaddrinfo(). Returns 0 on success, or a non-zero
 * EAI_* error code on failure (inspectable via gai_strerror()).
 * 
 * @param node Hostname or numeric IP string (or NULL depending on flags).
 * @param service Service name (e.g., "http") or decimal port string (e.g., "8080").
 * @param hints Optional criteria filtering family, socket type, protocol, and flags.
 * @param result Output pointer receiving the head of the allocated addrinfo list.
 * @return int Zero on success, or a non-zero getaddrinfo() error code.
 */
int tantalum_address_resolve(
    const char *node,
    const char *service,
    const struct addrinfo *hints,
    struct addrinfo **result
);

/**
 * @brief Free an addrinfo linked list allocated by tantalum_address_resolve().
 * 
 * Thin wrapper around freeaddrinfo(). Safe to pass NULL.
 * 
 * @param result Pointer to the addrinfo list to release.
 */
void tantalum_address_free(struct addrinfo *result);

#endif /* TANTALUM_ADDRESS_H */