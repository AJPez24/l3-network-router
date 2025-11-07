/*
 * stack.c
 */

#include <poll.h>

#include "stack.h"
#include "ethernet.h"
#include "ip.h"
#include "arp.h"
#include "tcp.h"

#define INPUTBUF_SIZE 4096

//Create interfaces
struct interface interface_1;
struct interface interface_2;

int main(int argc, char *argv[])
{
    //Create the file descriptors for each interface
    int fds1[2];
    int fds2[2];
    
    uint8_t frame[1600];
    ssize_t frame_len;

    char *local_vde_cmd1[] = { "vde_plug", "/tmp/net1.vde", NULL };
    char *local_vde_cmd2[] = { "vde_plug", "/tmp/net2.vde", NULL };

    
    char **vde_cmd1 = local_vde_cmd1;
    char **vde_cmd2 = local_vde_cmd2;

    if(connect_to_vde_switch(fds1, vde_cmd1) < 0) {
        printf("Could not connect to switch, exiting.\n");
        exit(1);
    }

    //printf("Interface1 sends on fds %d\n", fds1[1]);

    if(connect_to_vde_switch(fds2, vde_cmd2) < 0) {
        printf("Could not connect to switch, exiting.\n");
        exit(1);
    }

    //printf("Interface2 sends on fds %d\n", fds2[1]);


    //Fill interface 1
    //interface_1.ip_addr = 0x0214e98c;
    interface_1.ip_addr = 0x0a00a8c0; //ip addr 192.168.0.10
    uint64_t mac = 0x617a7a657061;
    memcpy(&interface_1.mac_addr, &mac, 6);
    interface_1.fd_in = fds1[0];
    interface_1.fd_out = fds1[1];

    //Fill interface 2
    interface_2.ip_addr = 0x020036bb;
    mac = 0x706b63756863;
    memcpy(&interface_2.mac_addr, &mac, 6);
    interface_2.fd_in = fds2[0];
    interface_2.fd_out = fds2[1];
    
    //Fill Routing table
    add_route(0x0014e98c, 0x00ffffff, 0x00000000, &interface_1, 0);
    add_route(0x000036bb, 0x0000ffff, 0x00000000, &interface_2, 1);
    add_route(0x00000000, 0x00000000, 0x010036bb, &interface_2, 2);

    //Fill ARP cache
    uint8_t mac1[6] = {0x6f, 0x62, 0x69, 0x77, 0x61, 0x6e}; //MAC address 6f 62 69 77 61 6e (obiwan)
    //add_arp(mac1, 0xd414e98c, 0); //IP address 140.233.20.212
    add_arp(mac1, 0x0400a8c0, 0); //IP address 192.168.0.10

    uint8_t mac2[6] = {0x61, 0x6e, 0x61, 0x6b, 0x69, 0x6e}; //MAC address 61 6e 61 6b 69 6e (anakin)
    add_arp(mac2, 0x010536bb, 1); //IP address 187.54.5.01

    //Initialize connections
    initialize_connections();

    //make pollfd structs
    struct pollfd pollfds[3];
    
    pollfds[0].fd = interface_1.fd_in;
    pollfds[0].events = POLLIN;

    pollfds[1].fd = interface_2.fd_in;
    pollfds[1].events = POLLIN;

    pollfds[2].fd = 0;
    pollfds[2].events = POLLIN;

    int num_ready;

    //Start getting frames
    while (1){
        num_ready = poll(pollfds, 3, -1);

        if (num_ready > 0){
            if (pollfds[0].revents == POLLIN){
                frame_len = receive_ethernet_frame(pollfds[0].fd, frame);
                check_ethernet(frame, frame_len, &interface_1);
            }

            if (pollfds[1].revents == POLLIN){
                frame_len = receive_ethernet_frame(pollfds[1].fd, frame);
                check_ethernet(frame, frame_len, &interface_2);
            }

            if (pollfds[2].revents == POLLIN){
                char inputbuf[INPUTBUF_SIZE];
                int read_bytes = read(0, inputbuf, INPUTBUF_SIZE);
                handle_tcp_input(inputbuf, read_bytes);
            }
        }
    }
}