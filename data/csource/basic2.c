#include <stdio.h>
#include <stddef.h>

// Line comment!
/*
 * Block comment!
*/


int main(int argc, char** argv) {
    for(size_t i = 0; i < argc; i++) {
        printf("arg: %s\n", argv[i]);
    }

    return 0;
}