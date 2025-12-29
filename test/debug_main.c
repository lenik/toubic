#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[]) {
    fprintf(stderr, "DEBUG: Program started with %d arguments\n", argc);
    fflush(stderr);
    
    if (argc > 1) {
        fprintf(stderr, "DEBUG: First argument is: %s\n", argv[1]);
        fflush(stderr);
    }
    
    printf("ToubiC: Turbo C 2.0-like Clang IDE v1.0.0\n");
    printf("Usage: %s [OPTIONS]\n", argv[0]);
    fflush(stdout);
    
    return 0;
}
