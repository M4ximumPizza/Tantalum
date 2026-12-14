CC = gcc
CFLAGS = -Wall -Wextra -Wpedantic -std=c11 -Iinclude -O2
DEPFLAGS = -MMD -MP
AR = ar
ARFLAGS = rcs

TARGET = libtantalum.a
SRC = src/socket.c src/address.c
OBJ = $(SRC:.c=.o)

TEST_SOCKET_SRC = tests/test_socket.c
TEST_SOCKET_TARGET = test_socket

TEST_ADDR_SRC = tests/test_address.c
TEST_ADDR_TARGET = test_address

TEST_BIND_SRC = tests/test_bind_listen.c
TEST_BIND_TARGET = test_bind_listen

TEST_ACCEPT_SRC = tests/test_accept.c
TEST_ACCEPT_TARGET = test_accept

TEST_CONNECT_SRC = tests/test_connect.c
TEST_CONNECT_TARGET = test_connect

TEST_TRANSMIT_SRC = tests/test_transmit.c
TEST_TRANSMIT_TARGET = test_transmit

TEST_SHUTDOWN_SRC = tests/test_shutdown.c
TEST_SHUTDOWN_TARGET = test_shutdown

TEST_METADATA_SRC = tests/test_metadata.c
TEST_METADATA_TARGET = test_metadata

TEST_RESOLVE_SRC = tests/test_resolve.c
TEST_RESOLVE_TARGET = test_resolve

TEST_TARGETS = $(TEST_SOCKET_TARGET) $(TEST_ADDR_TARGET) $(TEST_BIND_TARGET) $(TEST_ACCEPT_TARGET) $(TEST_CONNECT_TARGET) $(TEST_TRANSMIT_TARGET) $(TEST_SHUTDOWN_TARGET) $(TEST_METADATA_TARGET) $(TEST_RESOLVE_TARGET)

all: $(TARGET) $(TEST_TARGETS)

$(TARGET): $(OBJ)
	$(AR) $(ARFLAGS) $@ $^

src/%.o: src/%.c
	$(CC) $(CFLAGS) $(DEPFLAGS) -c $< -o $@

$(TEST_SOCKET_TARGET): $(TEST_SOCKET_SRC) $(TARGET)
	$(CC) $(CFLAGS) $(TEST_SOCKET_SRC) -L. -ltantalum -o $@

$(TEST_ADDR_TARGET): $(TEST_ADDR_SRC) $(TARGET)
	$(CC) $(CFLAGS) $(TEST_ADDR_SRC) -L. -ltantalum -o $@

$(TEST_BIND_TARGET): $(TEST_BIND_SRC) $(TARGET)
	$(CC) $(CFLAGS) $(TEST_BIND_SRC) -L. -ltantalum -o $@

$(TEST_ACCEPT_TARGET): $(TEST_ACCEPT_SRC) $(TARGET)
	$(CC) $(CFLAGS) $(TEST_ACCEPT_SRC) -L. -ltantalum -o $@

$(TEST_CONNECT_TARGET): $(TEST_CONNECT_SRC) $(TARGET)
	$(CC) $(CFLAGS) $(TEST_CONNECT_SRC) -L. -ltantalum -o $@

$(TEST_TRANSMIT_TARGET): $(TEST_TRANSMIT_SRC) $(TARGET)
	$(CC) $(CFLAGS) $(TEST_TRANSMIT_SRC) -L. -ltantalum -o $@

$(TEST_SHUTDOWN_TARGET): $(TEST_SHUTDOWN_SRC) $(TARGET)
	$(CC) $(CFLAGS) $(TEST_SHUTDOWN_SRC) -L. -ltantalum -o $@

$(TEST_METADATA_TARGET): $(TEST_METADATA_SRC) $(TARGET)
	$(CC) $(CFLAGS) $(TEST_METADATA_SRC) -L. -ltantalum -o $@

$(TEST_RESOLVE_TARGET): $(TEST_RESOLVE_SRC) $(TARGET)
	$(CC) $(CFLAGS) $(TEST_RESOLVE_SRC) -L. -ltantalum -o $@

test: all
	@set -e; \
	echo "========================================"; \
	echo "Running Tantalum Test Suite..."; \
	echo "========================================"; \
	./$(TEST_SOCKET_TARGET); \
	./$(TEST_ADDR_TARGET); \
	./$(TEST_BIND_TARGET); \
	./$(TEST_ACCEPT_TARGET); \
	./$(TEST_CONNECT_TARGET); \
	./$(TEST_TRANSMIT_TARGET); \
	./$(TEST_SHUTDOWN_TARGET); \
	./$(TEST_METADATA_TARGET); \
	./$(TEST_RESOLVE_TARGET); \
	echo "========================================"; \
	echo "All Tantalum tests passed successfully!"; \
	echo "========================================"

-include $(OBJ:.o=.d)

clean:
	rm -f $(OBJ) $(OBJ:.o=.d) $(TARGET) $(TEST_TARGETS)

.PHONY: all clean test