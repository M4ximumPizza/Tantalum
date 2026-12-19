#ifndef TANTALUM_SOCKET_H
#define TANTALUM_SOCKET_H

#include <sys/socket.h>
#include <sys/types.h>
#include <stddef.h>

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
 * @brief Shut down part or all of a full-duplex socket connection.
 * 
 * @param socket_fd The connected socket descriptor.
 * @param how Shutdown mode (SHUT_RD, SHUT_WR, or SHUT_RDWR).
 * @return int Zero on success, or -1 on error (with errno set).
 */
int tantalum_socket_shutdown(int socket_fd, int how);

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

/**
 * @brief Initiate a connection on a socket.
 * 
 * @param socket_fd The socket descriptor.
 * @param address Pointer to the target server address structure.
 * @param address_length Size of the address structure in bytes.
 * @return int Zero on success, or -1 on error (with errno set).
 */
int tantalum_socket_connect(
    int socket_fd,
    const struct sockaddr *address,
    socklen_t address_length
);

/**
 * @brief Send data through a connected socket.
 * 
 * @param socket_fd The connected socket descriptor.
 * @param buffer Pointer to the data buffer to send.
 * @param length Number of bytes to send.
 * @param flags Transmission flags (e.g., 0).
 * @return ssize_t Number of bytes sent on success, or -1 on error (with errno set).
 */
ssize_t tantalum_socket_send(
    int socket_fd,
    const void *buffer,
    size_t length,
    int flags
);

/**
 * @brief Receive data from a connected socket.
 * 
 * @param socket_fd The connected socket descriptor.
 * @param buffer Pointer to the buffer to store received data.
 * @param length Maximum number of bytes to receive.
 * @param flags Reception flags (e.g., 0).
 * @return ssize_t Number of bytes received on success, 0 on peer shutdown, or -1 on error (with errno set).
 */
ssize_t tantalum_socket_recv(
    int socket_fd,
    void *buffer,
    size_t length,
    int flags
);

/**
 * @brief Transmit a datagram to a specified destination address.
 * 
 * Thin POSIX wrapper around sendto(). Supports IPv4 and IPv6 destination
 * addresses without adding hidden send loops or altering native errno values.
 * 
 * @param sockfd Socket file descriptor (e.g., SOCK_DGRAM).
 * @param buf Pointer to the data buffer to transmit. May be NULL only when len == 0.
 * @param len Number of bytes to transmit.
 * @param flags Optional transmission flags (e.g., 0 or MSG_DONTWAIT).
 * @param dest_addr Destination socket address (struct sockaddr_in or sockaddr_in6 cast to sockaddr).
 * @param addrlen Size of the destination address structure in bytes.
 * @return ssize_t Number of bytes transmitted on success, or -1 on error (with errno set:
 *         e.g., EBADF, EFAULT, EINVAL, EMSGSIZE, ENOTSOCK, EAGAIN/EWOULDBLOCK, EINTR).
 */
ssize_t tantalum_socket_sendto(
    int sockfd,
    const void *buf,
    size_t len,
    int flags,
    const struct sockaddr *dest_addr,
    socklen_t addrlen
);

/**
 * @brief Retrieve the local address currently bound to a socket.
 * 
 * @param socket_fd The socket descriptor.
 * @param address Pointer to a sockaddr buffer to receive the local address.
 * @param address_length Pointer to size of the address buffer in bytes (value-result).
 * @return int Zero on success, or -1 on error (with errno set).
 */
int tantalum_socket_get_local_address(
    int socket_fd,
    struct sockaddr *address,
    socklen_t *address_length
);

/**
 * @brief Retrieve the address of the remote peer connected to a socket.
 * 
 * @param socket_fd The connected socket descriptor.
 * @param address Pointer to a sockaddr buffer to receive the peer address.
 * @param address_length Pointer to size of the address buffer in bytes (value-result).
 * @return int Zero on success, or -1 on error (with errno set).
 */
int tantalum_socket_get_peer_address(
    int socket_fd,
    struct sockaddr *address,
    socklen_t *address_length
);

#endif /* TANTALUM_SOCKET_H */