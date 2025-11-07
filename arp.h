/*
 * arp.h
 */

#include <stdio.h>
#include <stdlib.h>

#include "stack.h"

struct arp_info{
    uint16_t hardware;
    uint16_t protocol;
    uint8_t hardware_size;
    uint8_t protocol_size;
    uint16_t opcode;
    uint8_t sender_mac[6];
    uint8_t sender_ip[4];
    uint8_t target_mac[6];
    uint32_t target_ip;
};

void respond_arp(uint8_t* eframe, ssize_t length, struct interface* cur_iface);