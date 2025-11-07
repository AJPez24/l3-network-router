/*
 * ip.h
 */

#ifndef IP_H
#define IP_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <arpa/inet.h>

#define RTABLE_SIZE 3
#define ARP_CACHE_SIZE 2
#define INITIAL_TTL 64
#define IP_HEADER_LEN 20
#define ICMP_PROTOCOL 1
#define MAX_PACKET_LEN 1482
#define TCP_PROTOCOL 0x06

#include "stack.h"

 struct ip_header{
    uint8_t version_ihl; //Version and IHL each 4 bits
    uint8_t tos;
    uint16_t length;
    uint16_t id;
    uint16_t flags_offset; //flags are first 3 bits and offset is the rest
    uint8_t ttl;
    uint8_t protocol;
    uint16_t checksum;
    uint32_t source;
    uint32_t destination;
};

struct route{
    uint32_t destination;
    uint32_t genmask;
    uint32_t gateway;
    struct interface* interface;
};

struct arp_cache_element{
    uint8_t mac[6];
    uint32_t ipaddr;
};

void check_ip(uint8_t* eframe, ssize_t length, struct interface* cur_iface);
uint32_t ip_checksum(void* packet_header, uint32_t size);
void add_route(uint32_t dest, uint32_t gmask, uint32_t gway, struct interface* iface, int index);
void add_arp(uint8_t macaddr[6], uint32_t ipaddr, int index);
size_t create_packet(uint8_t* packet, uint32_t destination, uint32_t source, uint8_t protocol, uint8_t* payload, size_t payload_length);
void check_arp_cache(uint32_t ip_addr, uint8_t* mac);

#endif