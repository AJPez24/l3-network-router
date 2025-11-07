/*
 *stack.h
 */

#ifndef STACK_H //Got this from Pete's code because I kept 
#define STACK_H //running into header redefinition errors

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdint.h>
#include <string.h>
#include <arpa/inet.h>

#include "util.h"
#include "cs431vde.h"
#include "crc32.h"

#define MIN_FRAME_SIZE 50

struct interface{
    uint8_t mac_addr[6];
    uint32_t ip_addr;
    int fd_in;
    int fd_out;
};

#endif

