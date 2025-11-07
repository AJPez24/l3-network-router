/*
 * ip.c
 */

#include "ip.h"

#include "stack.h"
#include "ethernet.h"
#include "icmp.h"
#include "tcp.h"

struct route routing_table[RTABLE_SIZE];
struct arp_cache_element arp_cache[ARP_CACHE_SIZE];

void check_ip(uint8_t* eframe, ssize_t frame_len, struct interface* cur_iface){

    struct e_header* ethernet_header = (struct e_header*) eframe;
    struct ip_header *cur_packet_header = (struct ip_header*) (eframe + 14);


    uint8_t packet[1482];
    uint16_t packet_len = ntohs(cur_packet_header->length); 

    //segfault here
    memcpy(&packet, eframe + 14, packet_len);

    //void* packet_start = (void*) (((uint8_t*) eframe) + sizeof(struct e_header));
    

    // uint32_t ipsource = cur_packet_header->source;
    // printf("Ip source is %x\n", ipsource);

    char source_string[INET_ADDRSTRLEN];
    inet_ntop(2, &cur_packet_header->source, source_string, INET_ADDRSTRLEN);
    //printf("Source IP String is %s\n", source_string);

    char dest_string[INET_ADDRSTRLEN];
    inet_ntop(2, &cur_packet_header->destination, dest_string, INET_ADDRSTRLEN);
    //printf("Destination IP String is %s\n", dest_string);

    uint32_t ipdest = cur_packet_header->destination;
    //printf("ip destination is %x\n", ipdest);

    //uint16_t ip_size = htons(cur_packet_header->length);
    //printf("The ip packet length is %u\n", ip_size);


    //Check for TTL exceeded case
    if (cur_packet_header->ttl == 0){
        printf("dropping packet from %s to %s (TTL exceeded)\n", source_string, dest_string);
        return;
    }

    //Check for wrong length
    // if (ip_size + FULL_EHEADER_SIZE != frame_len){ 
    //     printf("dropping packet from %s (wrong length)\n", source_string);
    //     return;
    // }

    //Check for bad IP checksum
    uint16_t checksum;

    checksum = ip_checksum(cur_packet_header, IP_HEADER_LEN);

    if (checksum != 0){
        printf("dropping packet from %s (bad IP header checksum)\n", source_string);
        return;
    }

    //Check to see if the packet belongs to us
    //If it does, consume
    if (cur_packet_header->destination == cur_iface->ip_addr){
        printf("The packet from %s is addressed to us (consuming)\n", source_string);
        //Do TCP Stuff here

        //printf("The IP protocol is %s\n", binary_to_hex(&cur_packet_header->protocol, 1));

        if (cur_packet_header->protocol == TCP_PROTOCOL){
            handle_tcp(cur_iface, eframe, frame_len, packet, packet_len);
        }
        return;
    }

    //If ttl is 1, we don't route it
    if (cur_packet_header->ttl == 1){
        printf("dropping packet from %s to %s (TTL is 1 and does not belong to an adjacent network)\n", source_string, dest_string);
        printf("Sending ICMP message (TTL exceeded)\n");
        send_icmp(cur_iface, ethernet_header, packet, 11, 0); 
        return;
    }


    //Check for no route
    uint32_t found_gateway;
    struct interface* found_iface;
    for (int i = 0; i < RTABLE_SIZE; ++i){
        uint32_t route_address = ipdest & routing_table[i].genmask;
        if (route_address == routing_table[i].destination){
            //printf("found rout at table row %d\n", i); //delete later
            found_gateway = routing_table[i].gateway;
            found_iface = routing_table[i].interface;
            break;
        }
        //Case where the last item in the table doesn't match
        if (i == RTABLE_SIZE - 1){
            printf("dropping packet from %s to %s (no route)\n", source_string, dest_string);
            printf("Sending ICMP message (network unreachable)\n");
            send_icmp(cur_iface, ethernet_header, packet, 3, 0); 
            return;
        }
    }


    //Check for no ARP

    uint8_t found_mac[6];
    uint32_t ip_to_lookup;

    //If gateway is 0, then it means the target is on a network we're connected to
    //So we use the target IP to do the arp lookup
    if (found_gateway == 0){
        ip_to_lookup = cur_packet_header->destination;
    }
    else{
        ip_to_lookup = found_gateway;
    }
    for (int i = 0; i < ARP_CACHE_SIZE; ++i){

        //printf("The ip address to lookup is %s\n", binary_to_hex(&ip_to_lookup, 4));

        if (ip_to_lookup == arp_cache[i].ipaddr){
            //printf("found MAC address at arp cache row %d\n", i);
            memcpy(&found_mac[0], &arp_cache[i].mac[0], 6);
            break;
        }

        if (i == ARP_CACHE_SIZE - 1){
            printf("dropping packet from %s to %s (no ARP)\n", source_string, dest_string);
            printf("Sending ICMP message (host unreachable)\n");
            send_icmp(cur_iface, ethernet_header, packet, 3, 1);

            return;
        }
    }

    //printf("The Mac adress found is %s\n", binary_to_hex(&found_mac, 6));

    //If we get here, it means we have to route the packet

    //Decrement ttl
    cur_packet_header->ttl--;

    //Calculate new checksum (because we've now altered the data in the packet)
    cur_packet_header->checksum = 0;
    cur_packet_header->checksum = ip_checksum(cur_packet_header, IP_HEADER_LEN);

    //Make new eheader
    struct e_header outgoing_eheader;
    outgoing_eheader.type = 0x0008;
    memcpy(outgoing_eheader.dest, found_mac, 6);
    memcpy(outgoing_eheader.source, found_iface->mac_addr, 6);

    //printf("The outgoing frame has destination %s\n", binary_to_hex(outgoing_eheader.dest, 6));
    //printf("The outgoing frame has source %s\n", binary_to_hex(outgoing_eheader.source, 6));

    send_frame(found_iface->fd_out, &outgoing_eheader, packet, frame_len);

}




uint32_t ip_checksum(void* packet_header, uint32_t size){
    uint32_t count = size;
    uint16_t* addr = (uint16_t*) packet_header;
    uint16_t checksum;
    register long sum = 0;

    //Checksum function from RFC 1071
    while(count > 1 )  {
        sum += *addr++;
        count -= 2;
    }

    if( count > 0 ){
        sum += * (unsigned char *) addr;
    }

    while (sum>>16){
        sum = (sum & 0xffff) + (sum >> 16);
    }
    checksum = ~sum;

    return checksum;
}

void add_route(uint32_t dest, uint32_t gmask, uint32_t gway, struct interface* iface, int index){
    routing_table[index].destination = dest;
    routing_table[index].genmask = gmask;
    routing_table[index].gateway = gway;
    routing_table[index].interface = iface;
}

void add_arp(uint8_t macaddr[6], uint32_t ipaddr, int index){
    for (int i = 0; i < 6; ++i){
        arp_cache[index].mac[i] = macaddr[i];
    }

    arp_cache[index].ipaddr = ipaddr;
}


size_t create_packet(uint8_t* packet, uint32_t destination, uint32_t source, uint8_t protocol, uint8_t* payload, size_t payload_length){
    struct ip_header header;

    header.version_ihl = 0x45;
    header.tos = 0;
    header.length = htons(IP_HEADER_LEN + payload_length);
    header.id = 0;
    header.flags_offset = 0;
    header.ttl = INITIAL_TTL;
    header.protocol = protocol;
    header.checksum = 0;
    header.source = source;
    header.destination = destination;

    header.checksum = ip_checksum(&header, IP_HEADER_LEN);

    memcpy(packet, &header, IP_HEADER_LEN);
    memcpy(packet + IP_HEADER_LEN, payload, payload_length);

    return header.length;
}


void check_arp_cache(uint32_t ip_addr, uint8_t* mac){
    for (int i = 0; i < ARP_CACHE_SIZE; ++i){

        //printf("The ip address to lookup is %s\n", binary_to_hex(&ip_addr, 4));

        if (ip_addr == arp_cache[i].ipaddr){
            memcpy(mac, &arp_cache[i].mac[0], 6);
            break;
        }
    }
}

