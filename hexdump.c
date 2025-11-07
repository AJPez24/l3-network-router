/*
* hexdump.c
*/

#include "util.h"
#include <stdlib.h>
#include <stdio.h>
#include <fcntl.h>

#define BUFFSIZE 4096

int main(int argc, char *argv[]){
      
    int fd = 0;
    void* buf = malloc(BUFFSIZE);
    char* message;
    ssize_t bytes_read;

    if(argc > 1){
        char* filepath = argv[1];
        fd = open(filepath, O_RDONLY);
    }

    while((bytes_read = read(fd, buf, BUFFSIZE)) != 0){
        message = binary_to_hex(buf, bytes_read);
        printf("%s", message);
    }

    free(buf);
}