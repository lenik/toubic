#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[]) {
    printf("Minimal test working\n");
    if (argc > 1) {
        printf("First argument: %s\n", argv[1]);
    }
    return 0;
}
