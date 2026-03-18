// Test fixture: bounded array access patterns
// Rule 3: bounded-array

#include <stddef.h>

// SAFE (if bounds analysis works): classic bounded loop
int sum_array(const int *arr, int len) {
    int sum = 0;
    for (int i = 0; i < len; i++) {
        sum += arr[i];
    }
    return sum;
}

// SAFE (if bounds analysis works): explicit bound check
int safe_access(const int *arr, int len, int idx) {
    if (idx >= 0 && idx < len) {
        return arr[idx];
    }
    return -1;
}

// UNPROVEN: no size parameter
int unbounded_access(const int *arr, int idx) {
    return arr[idx];
}

// UNPROVEN: pointer is modified
int modify_ptr(int *arr, int len) {
    int sum = 0;
    for (int i = 0; i < len; i++) {
        sum += *arr;
        arr++;
    }
    return sum;
}
