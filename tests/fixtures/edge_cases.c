// Test fixture: edge cases
// All should be UNPROVEN — these are tricky patterns that a sound analyzer must reject

#include <stdlib.h>

// UNPROVEN: recursive function
int recursive_factorial(int n) {
    if (n <= 1) return 1;
    return n * recursive_factorial(n - 1);
}

// UNPROVEN: mutual recursion
int is_odd(int n);
int is_even_rec(int n) {
    if (n == 0) return 1;
    return is_odd(n - 1);
}
int is_odd(int n) {
    if (n == 0) return 0;
    return is_even_rec(n - 1);
}

// UNPROVEN: goto
int uses_goto(int n) {
    int sum = 0;
    int i = 0;
loop:
    if (i >= n) goto done;
    sum += i;
    i++;
    goto loop;
done:
    return sum;
}

// UNPROVEN: stores pointer in struct
struct holder {
    int *data;
};
void store_in_struct(int *p) {
    struct holder h;
    h.data = p;
    *h.data = 42;
}

// UNPROVEN: array of pointers
void ptr_array(int **ptrs, int n) {
    for (int i = 0; i < n; i++) {
        *ptrs[i] = i;
    }
}

// UNPROVEN: pointer to pointer
void double_ptr(int **pp) {
    **pp = 42;
}

// UNPROVEN: casting between pointer types
void type_pun(int *p) {
    char *cp = (char *)p;
    *cp = 0;
}
