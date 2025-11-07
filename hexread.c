/*
* hexread.c
*/

#include "util.h"
#include <stdlib.h>
#include <stdio.h>
#include <fcntl.h>

#define BUFFSIZE 4096

int main(int argc, char *argv[]){
      
    int fd = 0;
    char* buf = malloc(BUFFSIZE);
    void* message;
    ssize_t bytes_read;
    ssize_t* num_bytes = malloc(sizeof(ssize_t));

    if(argc > 1){
        char* filepath = argv[1];
        fd = open(filepath, O_RDONLY);
    }

    while((bytes_read = read(fd, buf, BUFFSIZE)) != 0){
        message = hex_to_binary(buf, num_bytes);
        for (int i = 0; i < *num_bytes; ++i){
            printf("%c", *((char*) message + i));
        }

        //Reset the buffer
        for (int i = 0; i < BUFFSIZE; ++i){
            *(buf + i) = '\0';
        }
    }

    free(buf);
}
