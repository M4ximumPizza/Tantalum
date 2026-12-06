#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <errno.h>
#include "tantalum/address.h"

int main(void) {
    int failures = 0;
    char ip_str[INET6_ADDRSTRLEN];

    printf("Starting Tantalum address management tests...\n");

    /* 1. Parse 127.0.0.1 into an IPv4 socket address */
    struct sockaddr_in addr_ipv4_1;
    unsigned short test_port_1 = 8080;
    if (tantalum_address_parse_ipv4("127.0.0.1", &addr_ipv4_1, test_port_1) < 0) {
        perror("Failed to parse IPv4 address 127.0.0.1");
        failures++;
    } else {
        if (!inet_ntop(AF_INET, &(addr_ipv4_1.sin_addr), ip_str, sizeof(ip_str))) {
            perror("inet_ntop failed for IPv4 #1");
            failures++;
        } else {
            if (strcmp(ip_str, "127.0.0.1") != 0) {
                fprintf(stderr, "IPv4 #1 mismatch: got %s, expected 127.0.0.1\n", ip_str);
                failures++;
            } else {
                printf("Successfully parsed and verified IPv4: %s\n", ip_str);
            }
        }

        if (ntohs(addr_ipv4_1.sin_port) != test_port_1) {
            fprintf(stderr, "IPv4 port mismatch: got %u, expected %u\n", ntohs(addr_ipv4_1.sin_port), test_port_1);
            failures++;
        }
    }

    /* 2. Parse ::1 into an IPv6 socket address */
    struct sockaddr_in6 addr_ipv6;
    unsigned short test_port_3 = 443;
    if (tantalum_address_parse_ipv6("::1", &addr_ipv6, test_port_3) < 0) {
        perror("Failed to parse IPv6 address ::1");
        failures++;
    } else {
        if (!inet_ntop(AF_INET6, &(addr_ipv6.sin6_addr), ip_str, sizeof(ip_str))) {
            perror("inet_ntop failed for IPv6");
            failures++;
        } else {
            if (strcmp(ip_str, "::1") != 0) {
                fprintf(stderr, "IPv6 mismatch: got %s, expected ::1\n", ip_str);
                failures++;
            } else {
                printf("Successfully parsed and verified IPv6: %s\n", ip_str);
            }
        }

        if (ntohs(addr_ipv6.sin6_port) != test_port_3) {
            fprintf(stderr, "IPv6 port mismatch: got %u, expected %u\n", ntohs(addr_ipv6.sin6_port), test_port_3);
            failures++;
        }
    }

    /* 3. Test invalid address error handling & errno reset */
    struct sockaddr_in dummy_v4;
    struct sockaddr_in6 dummy_v6;

    errno = 0;
    if (tantalum_address_parse_ipv4("999.999.999.999", &dummy_v4, 8080) != -1 || errno != EINVAL) {
        fprintf(stderr, "Expected EINVAL for invalid IPv4 address string.\n");
        failures++;
    } else {
        printf("Successfully caught invalid IPv4 string with EINVAL.\n");
    }

    errno = 0;
    if (tantalum_address_parse_ipv6("not-an-ipv6", &dummy_v6, 443) != -1 || errno != EINVAL) {
        fprintf(stderr, "Expected EINVAL for invalid IPv6 address string.\n");
        failures++;
    } else {
        printf("Successfully caught invalid IPv6 string with EINVAL.\n");
    }

    /* 4. Test NULL argument safety */
    errno = 0;
    if (tantalum_address_parse_ipv4(NULL, &dummy_v4, 8080) != -1 || errno != EINVAL) {
        fprintf(stderr, "Expected EINVAL for NULL IPv4 argument.\n");
        failures++;
    } else {
        printf("Successfully caught NULL IPv4 argument with EINVAL.\n");
    }

    errno = 0;
    if (tantalum_address_parse_ipv6("::1", NULL, 443) != -1 || errno != EINVAL) {
        fprintf(stderr, "Expected EINVAL for NULL IPv6 pointer output.\n");
        failures++;
    } else {
        printf("Successfully caught NULL IPv6 output pointer with EINVAL.\n");
    }

    if (failures > 0) {
        printf("Address management tests completed with %d failure(s).\n", failures);
        return 1;
    }

    printf("All address management tests completed successfully.\n");
    return 0;
}