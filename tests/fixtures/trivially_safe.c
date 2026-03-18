// Test fixture: functions with no pointers at all
// All functions here SHOULD be classified as SAFE (Rule 1: no-pointers)

int add(int a, int b) {
    return a + b;
}

int multiply(int x, int y) {
    return x * y;
}

int factorial(int n) {
    // Note: this is iterative, not recursive
    int result = 1;
    for (int i = 2; i <= n; i++) {
        result *= i;
    }
    return result;
}

int max(int a, int b) {
    return a > b ? a : b;
}

int is_even(int n) {
    return n % 2 == 0;
}

double average(double a, double b) {
    return (a + b) / 2.0;
}
