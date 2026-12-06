#ifndef TANTALUM_SOCKET_H
#define TANTALUM_SOCKET_H

#include <sys/socket.h>

/**
 * @brief Create an endpoint for communication and return a descriptor.
 * 
 * @param domain Communication domain (e.g., AF_INET, AF_INET6).
 * @param type Communication semantics (e.g., SOCK_STREAM, SOCK_DGRAM).
 * @param protocol Specific protocol to be used with the socket.
 * @return int Non-negative descriptor on success, or -1 on error (with errno set).
 */
int tantalum_socket_create(int domain, int type, int protocol);

/**
 * @brief Close a socket descriptor.
 * 
 * @param socket_fd The socket descriptor to close.
 * @return int Zero on success, or -1 on error (with errno set).
 */
int tantalum_socket_close(int socket_fd);

/**
 * @brief Set options on a socket.
 * 
 * @param socket_fd The socket descriptor.
 * @param level The protocol level at which the option resides (e.g., SOL_SOCKET).
 * @param option_name The specific option to modify (e.g., SO_REUSEADDR).
 * @param option_value Pointer to the value for the option.
 * @param option_length Size of the option value in bytes.
 * @return int Zero on success, or -1 on error (with errno set).
 */
int tantalum_socket_set_option(
    int socket_fd,
    int level,
    int option_name,
    const void *option_value,
    socklen_t option_length
);

/**
 * @brief Get options from a socket.
 * 
 * @param socket_fd The socket descriptor.
 * @param level The protocol level at which the option resides (e.g., SOL_SOCKET).
 * @param option_name The specific option to retrieve.
 * @param option_value Pointer to buffer where option value will be stored.
 * @param option_length Pointer to size of option value buffer.
 * @return int Zero on success, or -1 on error (with errno set).
 */
int tantalum_socket_get_option(
    int socket_fd,
    int level,
    int option_name,
    void *option_value,
    socklen_t *option_length
);

/**
 * @brief Bind a local address to a socket.
 * 
 * @param socket_fd The socket descriptor.
 * @param address Pointer to the socket address structure.
 * @param address_length Size of the address structure in bytes.
 * @return int Zero on success, or -1 on error (with errno set).
 */
int tantalum_socket_bind(
    int socket_fd,
    const struct sockaddr *address,
    socklen_t address_length
);

/**
 * @brief Mark a socket as passive to accept incoming connections.
 * 
 * @param socket_fd The socket descriptor.
 * @param backlog Maximum length of the pending connections queue.
 * @return int Zero on success, or -1 on error (with errno set).
 */
int tantalum_socket_listen(
    int socket_fd,
    int backlog
);

/**
 * @brief Accept a connection on a socket.
 * 
 * @param socket_fd The listening socket descriptor.
 * @param address Pointer to sockaddr structure to receive peer address.
 * @param address_length Pointer to size of address structure (value-result).
 * @return int Non-negative client descriptor on success, or -1 on error (with errno set).
 */
int tantalum_socket_accept(
    int socket_fd,
    struct sockaddr *address,
    socklen_t *address_length
);

#endif /* TANTALUM_SOCKET_H */