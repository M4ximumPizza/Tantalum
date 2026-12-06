#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#include <netinet/in.h>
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
        /* 4. Convert resulting binary address back into a printable string */
        if (!inet_ntop(AF_INET, &(addr_ipv4_1.sin_addr), ip_str, sizeof(ip_str))) {
            perror("inet_ntop failed for IPv4 #1");
            failures++;
        } else {
            /* 5. Verify that converted string matches original */
            if (strcmp(ip_str, "127.0.0.1") != 0) {
                fprintf(stderr, "IPv4 #1 mismatch: got %s, expected 127.0.0.1\n", ip_str);
                failures++;
            } else {
                printf("Successfully parsed and verified IPv4: %s\n", ip_str);
            }
        }

        /* 6. Verify port survives host/network byte-order conversion */
        if (ntohs(addr_ipv4_1.sin_port) != test_port_1) {
            fprintf(stderr, "IPv4 port mismatch: got %u, expected %u\n", ntohs(addr_ipv4_1.sin_port), test_port_1);
            failures++;
        } else {
            printf("IPv4 port correctly survived byte-order conversion: %u\n", ntohs(addr_ipv4_1.sin_port));
        }
    }

    /* 2. Parse 192.168.1.100 into an IPv4 socket address */
    struct sockaddr_in addr_ipv4_2;
    unsigned short test_port_2 = 9000;
    if (tantalum_address_parse_ipv4("192.168.1.100", &addr_ipv4_2, test_port_2) < 0) {
        perror("Failed to parse IPv4 address 192.168.1.100");
        failures++;
    } else {
        if (!inet_ntop(AF_INET, &(addr_ipv4_2.sin_addr), ip_str, sizeof(ip_str))) {
            perror("inet_ntop failed for IPv4 #2");
            failures++;
        } else if (strcmp(ip_str, "192.168.1.100") != 0) {
            fprintf(stderr, "IPv4 #2 mismatch: got %s, expected 192.168.1.100\n", ip_str);
            failures++;
        } else {
            printf("Successfully parsed and verified IPv4: %s\n", ip_str);
        }

        if (ntohs(addr_ipv4_2.sin_port) != test_port_2) {
            fprintf(stderr, "IPv4 port mismatch: got %u, expected %u\n", ntohs(addr_ipv4_2.sin_port), test_port_2);
            failures++;
        }
    }

    /* 3. Parse ::1 into an IPv6 socket address */
    struct sockaddr_in6 addr_ipv6;
    unsigned short test_port_3 = 443;
    if (tantalum_address_parse_ipv6("::1", &addr_ipv6, test_port_3) < 0) {
        perror("Failed to parse IPv6 address ::1");
        failures++;
    } else {
        /* 4. Convert resulting binary address back into a printable string */
        if (!inet_ntop(AF_INET6, &(addr_ipv6.sin6_addr), ip_str, sizeof(ip_str))) {
            perror("inet_ntop failed for IPv6");
            failures++;
        } else {
            /* 5. Verify converted string matches original */
            if (strcmp(ip_str, "::1") != 0) {
                fprintf(stderr, "IPv6 mismatch: got %s, expected ::1\n", ip_str);
                failures++;
            } else {
                printf("Successfully parsed and verified IPv6: %s\n", ip_str);
            }
        }

        /* 6. Verify port survives host/network byte-order conversion */
        if (ntohs(addr_ipv6.sin6_port) != test_port_3) {
            fprintf(stderr, "IPv6 port mismatch: got %u, expected %u\n", ntohs(addr_ipv6.sin6_port), test_port_3);
            failures++;
        } else {
            printf("IPv6 port correctly survived byte-order conversion: %u\n", ntohs(addr_ipv6.sin6_port));
        }
    }

    if (failures > 0) {
        printf("Address management tests completed with %d failure(s).\n", failures);
        return 1;
    }

    printf("All address management tests completed successfully.\n");
    return 0;
}