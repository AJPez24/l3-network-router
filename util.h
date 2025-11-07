/*
 * util.h
 */

#include <unistd.h>

char *binary_to_hex(void *data, ssize_t n);
void *hex_to_binary(char *hex, ssize_t *bin_bytes);

