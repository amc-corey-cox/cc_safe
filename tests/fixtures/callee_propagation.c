// Test fixture: callee safety propagation
// Rule 5: callee-propagation

// This is trivially safe (no pointers) — Rule 1
int pure_add(int a, int b) {
    return a + b;
}

// This is trivially safe (no pointers) — Rule 1
int pure_multiply(int a, int b) {
    return a * b;
}

// SAFE via propagation: only calls proven-safe functions
int compute(int a, int b) {
    int sum = pure_add(a, b);
    int prod = pure_multiply(a, b);
    return pure_add(sum, prod);
}

// SAFE via propagation: calls compute, which calls proven-safe functions
int double_compute(int a, int b) {
    return pure_add(compute(a, b), compute(b, a));
}

// UNPROVEN: calls an external function with a pointer
extern int external_read(const int *x);
int call_external(const int *p) {
    return external_read(p);
}
