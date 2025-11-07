/*
 * util.c
 */

#include "util.h"
#include <stdlib.h>

#define HEX_CHARS "0123456789abcdef"
#define HEX_BASE 16
#define CASE_DIFF 32

char *binary_to_hex(void *data, ssize_t n){
    char* hexrep = malloc((n * 3) + 1);

    unsigned char current;
    char first;
    char second;

    for (int i = 0; i < n; ++i){
        current = *((unsigned char*) data + i);
        first = HEX_CHARS[current / HEX_BASE];
        second = HEX_CHARS[current % HEX_BASE];

        *(hexrep + (3 * i)) = first;
        *(hexrep + (3 * i) + 1) = second;

        if (((i + 1) % HEX_BASE == 0) || (i + 1 == n)){
            *(hexrep + (3 * i) + 2) = '\n';
        }
        else {
            *(hexrep + (3 * i) + 2) = ' ';
        }
    }

    return hexrep;
}

void *hex_to_binary(char *hex, ssize_t *bin_bytes){
    unsigned char *binrep = malloc((sizeof(hex) / 2) + 1); //Plus 1 for null terminator

    char* ptr = hex;
    int num_bytes = 0;

    while (*ptr != '\0'){

        unsigned char value;

        while ((*ptr == ' ') || (*ptr == '\n')){
            ptr = ptr + 1;
        }

        if (*ptr == '\0'){
            break;
        }

        //first character found
        for (int i = 0; i < sizeof(HEX_CHARS); ++i){

            //Case where the character doesn't match a hex digit
            if(i == sizeof(HEX_CHARS) - 1){
                free(binrep);
                return NULL;
            }
            
            if((*ptr == HEX_CHARS[i]) || (((unsigned char) *ptr) + CASE_DIFF == (unsigned char) HEX_CHARS[i])){
                value = i * HEX_BASE;
                break;
            }
        }

        ptr = ptr + 1;

        while ((*ptr == ' ') || (*ptr == '\n')){
            ptr = ptr + 1;
        }

        if (*ptr == '\0'){
            break;
        }

        //second character found
        for (int i = 0; i < sizeof(HEX_CHARS); ++i){
            
            //Case where the character doesn't match a hex digit
            if(i == sizeof(HEX_CHARS) - 1){
                free(binrep);
                return NULL;
            }
            
            if((*ptr == HEX_CHARS[i]) || (((unsigned char) *ptr) + CASE_DIFF == (unsigned char) HEX_CHARS[i])){
                value += i;
                break;
            }
        }

        ptr = ptr + 1;

        *(binrep + num_bytes) = value;
        num_bytes++;
    }

    *(binrep + num_bytes) = '\0';

    *bin_bytes = num_bytes;

    return (void*) binrep;
}