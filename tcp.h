/*
 * tcp.h
 */

#include <stdio.h>
#include <stdlib.h>

#include "stack.h"
#include "ethernet.h"
#include "ip.h"

#define MAX_CONNECTIONS 10

#define CLOSED 0
#define LISTEN 1
#define SYN_RCVD 2
#define ESTAB 3

struct tcp_header{
    uint16_t source_port;
    uint16_t dest_port;
    uint32_t sequence_num;
    uint32_t ack_num;
    uint8_t offset_reserve;
    uint8_t res_flags;
    uint16_t window;
    uint16_t checksum;
    uint16_t urg_ptr;
    uint32_t options_padding;
};

struct psudo_header{
    uint32_t source_addr;
    uint32_t dest_addr;
    uint8_t zero;
    uint8_t protocol;
    uint16_t tcp_len;
};

struct connection{
    uint32_t ip_addr;
    uint8_t state; 
    int connection_number;
    int client_port;
    struct interface* i_face;
    uint32_t sequence_num;
    uint32_t expected_sequence;
};

int handle_tcp(struct interface* cur_iface, uint8_t* e_frame, ssize_t frame_size, 
               uint8_t* ip_packet, uint16_t packet_size);

void respond_tcp(struct interface* cur_iface, struct e_header* frame_header_in, 
             struct ip_header* packet_header_in, uint16_t source_out, uint16_t dest_out, 
             uint32_t seq_num_out, uint32_t ack_out, uint16_t tcp_size, uint8_t flags);

void send_tcp(struct interface* cur_iface, struct e_header* frame_header_out, 
              uint32_t ip_source, uint32_t ip_dest, uint8_t* tcp_payload, uint16_t source_out, uint16_t dest_out, 
              uint32_t seq_num_out, uint32_t ack_out, uint8_t tcp_size, uint8_t flags);

uint16_t tcp_checksum(uint32_t ip_source, uint32_t ip_dest, uint8_t ip_protocol, uint16_t tcp_len, uint8_t* tcp_full_data);

int handle_tcp_input(char* input, int size);

void initialize_connections();

 