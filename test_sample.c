#include <stdio.h>
#include <stdlib.h>

int main() {
    printf("=== ToubiC Test Program ===\n");
    printf("Testing basic C functionality:\n");
    
    // Test variables
    int x = 42;
    float y = 3.14f;
    char name[] = "ToubiC IDE";
    
    printf("Integer: %d\n", x);
    printf("Float: %.2f\n", y);
    printf("String: %s\n", name);
    
    // Test loop
    printf("Counting: ");
    for (int i = 1; i <= 5; i++) {
        printf("%d ", i);
    }
    printf("\n");
    
    // Test conditional
    if (x > 40) {
        printf("Condition test: PASSED\n");
    } else {
        printf("Condition test: FAILED\n");
    }
    
    printf("=== Test Complete ===\n");
    return 0;
}
