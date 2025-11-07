/*
 * ethernet.h
 */

#ifndef ETHERNET_H 
#define ETHERNET_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "stack.h"

#define E_HEADER_SIZE 14
#define FULL_EHEADER_SIZE 18

struct e_header{
    uint8_t dest[6];
    uint8_t source[6];
    uint16_t type;
};

 void check_ethernet(uint8_t* eframe, ssize_t length, struct interface* cur_iface);
 void send_frame(int fd, struct e_header* header, uint8_t* payload, ssize_t size);


#endif