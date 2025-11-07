/*
 * arp.c
 */

#include "arp.h"

#include "stack.h"
#include "ip.h"
#include "ethernet.h"



void respond_arp(uint8_t* eframe, ssize_t length, struct interface* cur_iface){

    struct arp_info* arp_request = (struct arp_info*) (eframe + E_HEADER_SIZE);

    if (arp_request->target_ip == cur_iface->ip_addr){

        struct arp_info arp_response;
        
        arp_response.hardware = arp_request->hardware;
        arp_response.protocol = arp_request->protocol;
        arp_response.hardware_size = arp_request->hardware_size;
        arp_response.protocol_size = arp_request->protocol_size;

        arp_response.opcode = htons(2);

        memcpy(&arp_response.sender_mac, &cur_iface->mac_addr, 6);
        memcpy(&arp_response.sender_ip, &cur_iface->ip_addr, 4);

        memcpy(&arp_response.target_mac, &arp_request->sender_mac, 6);
        arp_response.target_ip = *((uint32_t*) arp_request->sender_ip);

        struct e_header frame_header;
        memcpy(&frame_header.dest, &arp_request->sender_mac, 6);
        memcpy(&frame_header.source, cur_iface->mac_addr, 6);
        frame_header.type = 0x0608;

        send_frame(cur_iface->fd_out, &frame_header, (uint8_t*) &arp_response, 64);
    }

    return;
}