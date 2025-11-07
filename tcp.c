/*
 * arp.c
 */

#include "tcp.h"

#define THIS_PORT 4000

#define SYN_FLAG 0x0002
#define SYN_ACK_FLAG 0x0012
#define ACK_FLAG 0x0010
#define FIN_FLAG 0x0001
#define ACK_FIN_FLAG 0x0011
#define PSH_FLAG 0x0008
#define PSH_ACK_FLAG 0x0018

uint32_t seq_num_in;

struct connection connections[MAX_CONNECTIONS];

int handle_tcp(struct interface* cur_iface, uint8_t* e_frame, ssize_t frame_size, uint8_t* ip_packet, uint16_t packet_size){
    //printf("\nRecieved new TCP segment\n");
    //Testing
    // for (int i = 0; i < MAX_CONNECTIONS; ++i){
    //     printf("The ip adress of connection %d is %s\n", connections[i].connection_number, binary_to_hex(&connections[i].ip_addr, 4));
    // }

    struct e_header* frame_header = (struct e_header*) e_frame;
    struct ip_header* packet_header = (struct ip_header*) ip_packet;
    struct tcp_header* seg_header = (struct tcp_header*) (ip_packet + sizeof(struct ip_header));
    uint8_t segment_header_len = ((seg_header->offset_reserve & 0xf0) / 16) * 4;

    uint8_t* tcp_data = (uint8_t*) seg_header + segment_header_len;
    struct connection* current_connection = NULL;

    uint16_t full_tcp_len = packet_size - sizeof(struct ip_header);
    uint16_t tcp_data_len = full_tcp_len - segment_header_len;

    seq_num_in = ntohl(seg_header->sequence_num);

    //Check to make sure it's addressed to our port
    if (ntohs(seg_header->dest_port) != THIS_PORT){
        printf("dropping TCP segment (not for this port)\n");
        return -1;
    }

    //Check to see if connection is already set up with this ip and client port
    //If connection is set up but closed, listen
    for (int i = 0; i < MAX_CONNECTIONS; ++i){
        if (connections[i].ip_addr == packet_header->source && connections[i].client_port == seg_header->source_port){
            current_connection = &connections[i];
            //printf("Found connection already set up. Number:%d\n", current_connection->connection_number);

            if (current_connection->state == CLOSED){
                current_connection->state = LISTEN;
            }
        }
    }
    
    //if current connection still hasnt been assigned, add connection
    if (current_connection == NULL){
        //Add connection
        for (int i = 0; i < MAX_CONNECTIONS; ++i){
            if (connections[i].state == CLOSED){
                connections[i].ip_addr = packet_header->source;
                connections[i].state = LISTEN;
                connections[i].connection_number = i + 1;
                connections[i].client_port = seg_header->source_port;
                connections[i].i_face = cur_iface;
                connections[i].sequence_num = htonl(0x58fa5201); //Arbitrarily chosen from TCP packets in the notes
                connections[i].expected_sequence = 0;

                current_connection = &connections[i];

                //printf("Adding new connection. Number:%d\n", current_connection->connection_number);
                break;
            }
        }
        if (current_connection->state == CLOSED){
            printf("Couldn't add connection");
            return -1;
        }    
    }
   
    //now current connection is set

    current_connection->expected_sequence = seq_num_in + tcp_data_len;
    //Check to see that the checksum is good

    uint16_t expected_checksum = tcp_checksum(packet_header->source, packet_header->destination, 
                                              packet_header->protocol, full_tcp_len, (uint8_t*) seg_header);


    if (expected_checksum != 0){
        printf("dropping TCP segment (bad checksum)\n");
        return -1;
    }

    if (seg_header->res_flags == SYN_FLAG){
        if (current_connection->state != LISTEN){
            printf("dropping TCP segment (attemp to sync when we are not listening)\n");
            return -1;
        }

        //printf("Sending SYN ACK\n");
        //send SYN, ACK 
        respond_tcp(cur_iface, frame_header, packet_header, seg_header->dest_port, seg_header->source_port,
                 current_connection->sequence_num, seq_num_in + 1, sizeof(struct tcp_header), SYN_ACK_FLAG);

        current_connection->state = SYN_RCVD;
        current_connection->sequence_num++;
        return 0;
    }

    if (seg_header->res_flags == ACK_FLAG){
        if (current_connection->state == SYN_RCVD){
            current_connection->state = ESTAB;
            return 0;
        }
    }

    if (current_connection->state == ESTAB){
        if ((seg_header->res_flags & 0x0001) == FIN_FLAG){
            //printf("Revieced FIN flag\n");
            //Send ACK
            //printf("Sending ACK");
            respond_tcp(cur_iface, frame_header, packet_header, seg_header->dest_port, seg_header->source_port,
                        current_connection->sequence_num, seq_num_in + tcp_data_len + 1, sizeof(struct tcp_header), ACK_FLAG);
            //Send FIN, ACK
            //printf("Sending FIN ACK\n");
            respond_tcp(cur_iface, frame_header, packet_header, seg_header->dest_port, seg_header->source_port,
                        current_connection->sequence_num, seq_num_in + tcp_data_len + 1, sizeof(struct tcp_header), ACK_FIN_FLAG);

            current_connection->state = CLOSED;
            return 0;
        }

        //There's no data, its just an ACK so don't need to do anything
        if (tcp_data_len == 0){
            return 0;
        }

        //send ACK
        //printf("Sending ACK\n");
        respond_tcp(cur_iface, frame_header, packet_header, seg_header->dest_port, seg_header->source_port,
            current_connection->sequence_num, seq_num_in + tcp_data_len, sizeof(struct tcp_header), ACK_FLAG);


        char ip_string[INET_ADDRSTRLEN];
        inet_ntop(2, &current_connection->ip_addr, ip_string, INET_ADDRSTRLEN);

        char data_string[tcp_data_len + 1];
        data_string[tcp_data_len] = '\0';
        memcpy(data_string, tcp_data, tcp_data_len);

        printf("Connection %d (%s): ", current_connection->connection_number, ip_string);
        printf("%s", data_string);
        return 0;
    }

    return -1;

}

void respond_tcp(struct interface* cur_iface, struct e_header* frame_header_in, 
             struct ip_header* packet_header_in, uint16_t source_out, uint16_t dest_out, 
             uint32_t seq_num_out, uint32_t ack_out, uint16_t tcp_size, uint8_t flags){

    struct e_header frame_header_out;
    struct tcp_header segment_header_out;

    memcpy(frame_header_out.dest, frame_header_in->source, 6);
    memcpy(frame_header_out.source, frame_header_in->dest, 6);
    frame_header_out.type = htons(0x0800); //ip

    segment_header_out.source_port = source_out;
    segment_header_out.dest_port = dest_out;
    segment_header_out.sequence_num = htonl(seq_num_out);
    segment_header_out.ack_num = htonl(ack_out);
    segment_header_out.offset_reserve = 6 * 16; //Our headers are fixed size, and we want the off set field to be 0110 (6)
    segment_header_out.res_flags = flags;
    segment_header_out.window = htons(65535);
    segment_header_out.checksum = 0; //Set to 0 first
    segment_header_out.urg_ptr = 0;
    segment_header_out.options_padding = 0;

    segment_header_out.checksum = tcp_checksum(packet_header_in->destination, packet_header_in->source, 0x06, 
                                               tcp_size, (uint8_t*) &segment_header_out);


    uint8_t* packet_out = malloc(IP_HEADER_LEN + (tcp_size));

    create_packet(packet_out, packet_header_in->source, packet_header_in->destination,
                  0x06, (uint8_t*) &segment_header_out, tcp_size); 

    send_frame(cur_iface->fd_out, &frame_header_out, packet_out, FULL_EHEADER_SIZE + IP_HEADER_LEN + tcp_size);

}

uint16_t tcp_checksum(uint32_t ip_source, uint32_t ip_dest, uint8_t ip_protocol, uint16_t tcp_size, uint8_t* tcp_full_data){
    struct psudo_header ps_header;

    ps_header.source_addr = ip_source;
    ps_header.dest_addr = ip_dest;
    ps_header.zero = 0;
    ps_header.protocol = ip_protocol;
    ps_header.tcp_len = htons(tcp_size);

    uint8_t* checksum_buf = malloc((tcp_size) + sizeof(struct psudo_header));
    memcpy(checksum_buf, &ps_header, sizeof(struct psudo_header));
    memcpy(checksum_buf + sizeof(struct psudo_header), tcp_full_data, tcp_size);

    uint32_t checksum = ip_checksum(checksum_buf, (tcp_size) + sizeof(struct psudo_header));
    free(checksum_buf);

    return checksum;
}

int handle_tcp_input(char* input, int size){
    char buf[size + 1];
    buf[size] = '\0';
    memcpy(buf, input, size);

    //printf("\nThe user input is \n%s\n\n", buf);

    int target_number;
    if ((target_number = atoi(buf)) == 0){
        printf("Connection not specified\n");
        return -1;
    }
    //printf("Target connection is %d\n", target_number);

    char* message = malloc(size);
    memset(message, 0, size);

    //Find the first space, and consider the content after as the message
    char* ptr = buf;
    int offset = 0;
    while(*ptr != ' '){
        ptr ++;
        offset++;
    }
    ptr++;
    offset++;

    memcpy(message, ptr, size - offset);

    //find connection
    struct connection* target_connection = NULL;
    for (int i = 0; i < MAX_CONNECTIONS; ++i){
        if(connections[i].connection_number == target_number){
            target_connection = &connections[i];
        }
    }

    if (target_connection == NULL){
        printf("Couldn't find specified connection number\n");
        return -1;
    }

    if (target_connection->state != ESTAB){
        printf("Specified connection has not been established\n");
        return -1;
    }

    //printf("The IP adress that we're arping is %s\n", binary_to_hex(&target_connection->ip_addr, 4));

    //Get mac address from ip
    uint8_t* target_mac = malloc(6); //size of mac address
    *target_mac = 0;
    check_arp_cache(target_connection->ip_addr, target_mac);
    if (*target_mac == 0){
        printf("Couldn't find MAC address\n");
        return -1;
    }

    //Make ethernet header
    struct e_header* e_header_out = malloc(sizeof(struct e_header));
    memcpy(e_header_out->dest, target_mac, 6);
    memcpy(e_header_out->source, target_connection->i_face->mac_addr, 6);
    e_header_out->type = htons(0x0800); //ip


    //If message was the "end flag"
    if (strcmp(message, "-end\n") == 0){
        send_tcp(target_connection->i_face, e_header_out, target_connection->i_face->ip_addr, 
                 target_connection->ip_addr, (uint8_t*) message, THIS_PORT, target_connection->client_port, 
                 target_connection->sequence_num, target_connection->expected_sequence, sizeof(struct tcp_header), ACK_FIN_FLAG);

        free(target_mac);
        free(e_header_out);
        return 0;
    }
 
    send_tcp(target_connection->i_face, e_header_out, target_connection->i_face->ip_addr, 
             target_connection->ip_addr, (uint8_t*) message, THIS_PORT, target_connection->client_port, 
             target_connection->sequence_num, target_connection->expected_sequence, sizeof(struct tcp_header) + (size - offset), PSH_ACK_FLAG);


    //Increment sequence number by amount of bytes we sent
    target_connection->sequence_num += (size - offset);


    free(target_mac);
    free(e_header_out);
    return 0;
}

void send_tcp(struct interface* cur_iface, struct e_header* frame_header_out, 
              uint32_t ip_source, uint32_t ip_dest, uint8_t* tcp_payload, uint16_t source_out, uint16_t dest_out, 
              uint32_t seq_num_out, uint32_t ack_out, uint8_t tcp_size, uint8_t flags){

    struct tcp_header segment_header_out;

    segment_header_out.source_port = htons(source_out);
    segment_header_out.dest_port = dest_out;
    segment_header_out.sequence_num = htonl(seq_num_out);
    segment_header_out.ack_num = htonl(ack_out);
    segment_header_out.offset_reserve = 6 * 16; //Our headers are fixed size, and we want the off set field to be 0110 (6)
    segment_header_out.res_flags = flags;
    segment_header_out.window = htons(65535);
    segment_header_out.checksum = 0; //Set to 0 first
    segment_header_out.urg_ptr = 0;
    segment_header_out.options_padding = 0;

    uint8_t* tcp_full = malloc(tcp_size);
    memcpy(tcp_full, &segment_header_out, sizeof(struct tcp_header));
    memcpy(tcp_full + sizeof(struct tcp_header), tcp_payload, (tcp_size) - sizeof(struct tcp_header));

    segment_header_out.checksum = tcp_checksum(ip_source, ip_dest, 0x06, tcp_size, tcp_full);
    memcpy(tcp_full, &segment_header_out, sizeof(struct tcp_header));

    uint8_t* packet_out = malloc(IP_HEADER_LEN + (tcp_size));

    create_packet(packet_out, ip_dest, ip_source, 0x06, tcp_full, tcp_size); 

    send_frame(cur_iface->fd_out, frame_header_out, packet_out, FULL_EHEADER_SIZE + IP_HEADER_LEN + tcp_size);
}


void initialize_connections(){
    for (int i = 0; i < MAX_CONNECTIONS; ++i){
        connections[i].state = CLOSED;
        connections[i].connection_number = i + 1;
    }
}