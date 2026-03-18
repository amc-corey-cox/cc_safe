// Test fixture: single-dereference read-only pointer parameters
// Functions marked SAFE should be classified as SAFE (Rule 2: single-deref-readonly)
// Functions marked UNPROVEN should be classified as UNPROVEN

// SAFE: reads a single value through pointer, never writes
int read_value(const int *p) {
    return *p;
}

// SAFE: reads one value from each pointer
int add_pointed(const int *a, const int *b) {
    return *a + *b;
}

// UNPROVEN: writes through the pointer
void write_value(int *p) {
    *p = 42;
}

// UNPROVEN: dereferences twice
int double_deref(const int *p) {
    int x = *p;
    int y = *p;
    return x + y;
}

// UNPROVEN: assigns pointer to another variable
int alias_ptr(const int *p) {
    const int *q = p;
    return *q;
}

// UNPROVEN: does arithmetic on pointer
int ptr_arith(const int *p) {
    return *(p + 1);
}

// UNPROVEN: passes pointer to another function
int pass_along(const int *p) {
    return read_value(p);
}
