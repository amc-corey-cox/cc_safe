# csafe Classification Rules

## Overview

Each rule is a self-contained, testable module. A function is classified as SAFE only if at least one rule proves it safe. Rules are applied in order; the first match wins.

Before any rule is checked, automatic UNPROVEN conditions apply:
- Variadic functions (va_list, va_arg)
- Function pointer usage (direct or via parameter)
- Void pointer usage
- setjmp/longjmp
- Signal handler installation

---

## Rule 1: No Pointers (`no-pointers`)

**Condition:** The function takes no pointer parameters, declares no pointer locals, performs no pointer operations, and does not return a pointer.

**Rationale:** A function with no pointers cannot have memory safety issues related to pointers. This catches pure arithmetic functions, simple logic, etc.

**What it proves:** Trivial memory safety — no pointer operations exist to be unsafe.

**SEI CERT reference:** N/A (absence of the concern)

---

## Rule 2: Single-Dereference Read-Only Parameter (`single-deref-readonly`)

**Condition:** Every pointer parameter in the function is:
- Dereferenced at most once
- Never written through
- Never assigned to any other variable
- Never passed to any other function
- Never subjected to arithmetic
- Never stored in a struct, global, or returned

The function must have no local pointer variables and must not return a pointer.

**Rationale:** A single read-only dereference is equivalent to pass-by-reference of a single value. The pointer cannot be used unsafely if it's only read once and never escapes.

**What it proves:** The pointer is used in the most restricted possible way. No aliasing, no mutation, no escape.

**SEI CERT reference:** EXP36-C (pointer conversion), ARR30-C (bounds)

---

## Rule 3: Bounded Array Access (`bounded-array`)

**Condition:** A pointer parameter with a corresponding size/length parameter where:
- Array access indices are provably `< length` (loop bounded by the length parameter, or explicit comparison)
- The pointer is not modified (no `ptr++`)
- The pointer is not stored or returned
- The pointer is not passed to an unproven function
- The function has no local pointer variables

**Rationale:** If array access is bounded by a co-parameter and the pointer doesn't escape, the access pattern is safe.

**What it proves:** Array accesses are within bounds (assuming the caller provides a correct length).

**SEI CERT reference:** ARR30-C, ARR38-C (bounds checking)

**Note:** The bounds analysis is currently conservative. The index expression must directly use the size parameter in a recognizable pattern (e.g., `for (i = 0; i < len; i++) arr[i]`). Complex index expressions are not yet analyzed.

---

## Rule 4: Stack-Local Lifecycle (`stack-local-lifecycle`)

**Condition:** Every local pointer in the function is:
- Allocated via malloc/calloc within the function
- Freed within the same function
- Not stored in any struct, global, or returned
- Not assigned to another variable
- If passed to a function, that function must be proven safe

The function must have no pointer parameters and must not return a pointer.

**Rationale:** A pointer with a fully contained lifecycle (alloc → use → free, all within one function) cannot cause use-after-free or leaks outside the function scope.

**What it proves:** Memory lifecycle is fully local — no leaks, no dangling pointers escape.

**SEI CERT reference:** MEM30-C (use after free), MEM31-C (free only what you allocated), MEM34-C (ensure adequate storage)

---

## Rule 5: Callee Safety Propagation (`callee-propagation`)

**Condition:** The function:
- Does not return a pointer
- No pointer escapes (stored, returned, assigned to other variables)
- All callees (except malloc/calloc/realloc/free) are proven safe
- Local allocated pointers are also freed

**Rationale:** If every function you call is safe, and your own pointer handling doesn't introduce new risks, you're safe too. This is the rule that makes bottom-up analysis powerful — safety proven at the leaves propagates upward through the callgraph.

**What it proves:** The function composes safe operations safely.

**SEI CERT reference:** Composite — inherits the safety properties of its callees.
