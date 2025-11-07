/*
 * icmp.c
 */

#include "icmp.h"

#include "stack.h"
#include "ethernet.h"
#include "ip.h"

void send_icmp(struct interface* cur_iface, struct e_header* recieved_eheader, uint8_t* recieved_packet, uint8_t type, uint8_t code){
    
    struct ip_header* recieved_ip_header = (struct ip_header*) recieved_packet;
    struct e_header eheader_out;
    struct icmp_info icmp_data;

    uint8_t icmp_payload[IP_HEADER_LEN + 8]; //Plus 8 because rfc 792 says we pass the iheader + the first 64 bits of the payload

    memcpy(&eheader_out.dest, &recieved_eheader->source, 6);
    memcpy(&eheader_out.source, &recieved_eheader->dest, 6);
    eheader_out.type = 8;

    icmp_data.code = code;
    icmp_data.type = type;
    icmp_data.checksum = 0;
    icmp_data.unused = 0;

    memcpy(icmp_payload, recieved_packet, IP_HEADER_LEN + 8);

    uint8_t icmp_full[sizeof(struct icmp_info) + IP_HEADER_LEN + 8];

    memcpy(icmp_full, &icmp_data, sizeof(struct icmp_info));
    memcpy(icmp_full + sizeof(struct icmp_info), icmp_payload, IP_HEADER_LEN + 8);
    icmp_data.checksum = ip_checksum(icmp_full, sizeof(struct icmp_info) + IP_HEADER_LEN + 8); //checksum algorithm is the same as ip
    memcpy(icmp_full, &icmp_data, sizeof(struct icmp_info));

    //printf("ICMP Full is \n%s\n", binary_to_hex(icmp_full, sizeof(struct icmp_info) + IP_HEADER_LEN + 8));

    //printf("The icmp checksum is %x\n", icmp_data.checksum);

    uint8_t packet_out[IP_HEADER_LEN + sizeof(struct icmp_info) + IP_HEADER_LEN + 8];
    ssize_t packet_out_length = IP_HEADER_LEN + sizeof(struct icmp_info) + IP_HEADER_LEN + 8;
    create_packet(packet_out, recieved_ip_header->source, cur_iface->ip_addr, ICMP_PROTOCOL, icmp_full, sizeof(struct icmp_info) + IP_HEADER_LEN + 8);

    //printf("sending to file descriptor %d\n", cur_iface->fd_out);
    send_frame(cur_iface->fd_out, &eheader_out, packet_out, sizeof(eheader_out) + packet_out_length + 4); //+4 for the ethernet checksum
}