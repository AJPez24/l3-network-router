/*
 * icmp.h
 */

#include <stdio.h>
#include <stdlib.h>

#include "stack.h"
#include "ethernet.h"
#include "ip.h"

struct icmp_info{
    uint8_t type;
    uint8_t code;
    uint16_t checksum;
    uint32_t unused;
};

void send_icmp(struct interface* cur_iface, struct e_header* recieved_eheader, uint8_t* recieved_packet, uint8_t type, uint8_t code);