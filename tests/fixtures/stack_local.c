// Test fixture: stack-local pointer lifecycle
// Rule 4: stack-local-lifecycle

#include <stdlib.h>
#include <string.h>

// SAFE: allocate, use, free within same function
int local_alloc_and_free(int n) {
    int *buf = (int *)malloc(n * sizeof(int));
    if (!buf) return -1;
    for (int i = 0; i < n; i++) {
        buf[i] = i;
    }
    int sum = 0;
    for (int i = 0; i < n; i++) {
        sum += buf[i];
    }
    free(buf);
    return sum;
}

// UNPROVEN: allocated but never freed (memory leak)
int *leak_alloc(int n) {
    int *buf = (int *)malloc(n * sizeof(int));
    return buf;
}

// UNPROVEN: pointer escapes via return
int *escape_return(int n) {
    int *buf = (int *)malloc(n * sizeof(int));
    for (int i = 0; i < n; i++) {
        buf[i] = i;
    }
    return buf;
}

// UNPROVEN: freed but also returned (use-after-free pattern)
int *free_and_return(int n) {
    int *buf = (int *)malloc(n * sizeof(int));
    free(buf);
    return buf;
}
