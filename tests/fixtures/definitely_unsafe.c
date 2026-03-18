// Test fixture: patterns that must ALWAYS be classified as UNPROVEN
// These test the soundness guarantee — none of these should ever be SAFE

#include <stdlib.h>
#include <setjmp.h>
#include <signal.h>
#include <stdarg.h>

// UNPROVEN: uses void pointer
void use_void_ptr(void *p) {
    int *ip = (int *)p;
    *ip = 42;
}

// UNPROVEN: variadic function
int sum_varargs(int count, ...) {
    va_list args;
    va_start(args, count);
    int sum = 0;
    for (int i = 0; i < count; i++) {
        sum += va_arg(args, int);
    }
    va_end(args);
    return sum;
}

// UNPROVEN: function pointer usage
typedef int (*operation)(int, int);
int apply_op(operation op, int a, int b) {
    return op(a, b);
}

// UNPROVEN: uses setjmp
jmp_buf env;
int uses_setjmp(void) {
    if (setjmp(env) == 0) {
        return 1;
    }
    return 0;
}

// UNPROVEN: installs signal handler
void handler(int sig) {
    (void)sig;
}
void uses_signal(void) {
    signal(SIGINT, handler);
}

// UNPROVEN: double free
void double_free(void) {
    int *p = (int *)malloc(sizeof(int));
    free(p);
    free(p);
}

// UNPROVEN: use after free
int use_after_free(void) {
    int *p = (int *)malloc(sizeof(int));
    *p = 42;
    free(p);
    return *p;
}

// UNPROVEN: null dereference possibility
int maybe_null(int *p) {
    return *p;  // no null check
}
