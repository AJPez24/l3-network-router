/*
 * ethernet.c
 */

#include "ethernet.h"

#include "stack.h"
#include "arp.h"
#include "ip.h"

#define MAX_FRAME_LEN 1500

 void check_ethernet(uint8_t* eframe, ssize_t length, struct interface* cur_iface){
    struct e_header *cur_header = (struct e_header*) eframe;

    //case where frame is too small
    if(length < MIN_FRAME_SIZE){
        printf("ignoring %zd-byte frame (short)\n", length);
        return;
    }
    //uint32_t fcs = *((uint32_t*) (((uint8_t*) eframe) + length - 4));
    //uint32_t expected_fcs = crc32(0, eframe, length - 4);
    //Case where frame check sequence doesn't match
    // if(fcs != expected_fcs){
    //     printf("ignoring %zd-byte frame (bad fcs: got 0x%x expected 0x%x)\n", length, fcs, expected_fcs);
    //     return;
    // }
    char* source;
    source = binary_to_hex(&cur_header->source, 6);

    //case where target destination is ours, so we take it
    //bitwise AND because uint64 has too many bytes
    uint64_t destination = *((uint64_t*) &cur_header->dest[0]) & 0x00ffffffffffff; 
    //printf("The frames destination is %lx\n", destination);
    //printf("This interface is accepting frames sent to mac %s\n", binary_to_hex(cur_iface->mac_addr, 6));
    if(destination == *(uint64_t*) cur_iface->mac_addr){
        printf("received %ld-byte frame for me from %s", length, binary_to_hex(&cur_header->source, 6));
        if (cur_header->type == 0x0008){ //ip
            check_ip(eframe, length, cur_iface);
        }
        else if (cur_header->type == 0x0608){ //arp
            respond_arp(eframe, length, cur_iface);
        } 
        else{
            printf("ignoring %zd-byte frame (unrecognized type)\n", length);
        }
    }
    //case where frame is a broadcast frame, so we take it
    else if(destination == 0xffffffffffff){
        printf("received %zd-byte broadcast frame from %s", length, source);
        if (cur_header->type == 0x0608){ //arp
            printf("Responding to ARP request\n");
            respond_arp(eframe, length, cur_iface);
        } 
        else{
            printf("ignoring frame (broadcast)\n");
        }
    }
    //frame is not ours and not broadcasted
    else{
        printf("ignoring %zd-byte frame (not for me)\n", length);
    }
}

void send_frame(int fd, struct e_header* header, uint8_t* payload, ssize_t size){
    uint8_t* buf = malloc(size);
    
    memcpy(buf, header, 14);
    memcpy(buf + 14, payload, size - 18);

    uint32_t fcs = crc32(0, buf, size - 4);

    memcpy(buf + (size - 4), &fcs, 4);

    //printf("Sending the following frame to fd %d\n%s\n", fd, binary_to_hex(buf, size));

    send_ethernet_frame(fd, buf, size);

}
