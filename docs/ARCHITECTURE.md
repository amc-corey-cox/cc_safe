# csafe Architecture

## Pipeline

```
Source Code (.c/.h files)
        │
        ▼
┌─────────────────────┐
│  Clang Frontend      │  Parse using libTooling / Clang AST
│  AST Generation      │
└────────┬────────────┘
         │
         ▼
┌─────────────────────┐
│  ASTWalker           │  Extract function signatures, pointer usage,
│  (FunctionVisitor)   │  callees, allocations, frees
└────────┬────────────┘
         │
         ▼
┌─────────────────────┐
│  CallGraphBuilder    │  Build whole-program callgraph
│  + Topo Sort         │  Topological sort (leaves first)
│  + Cycle Detection   │  Recursive functions → UNPROVEN
└────────┬────────────┘
         │
         ▼
┌─────────────────────┐
│  Analyzer            │  Bottom-up: walk from leaves toward roots
│  (Rule Engine)       │  Apply rules in order; first match wins
└────────┬────────────┘
         │
         ▼
┌─────────────────────┐
│  Reporter            │  JSON + human-readable text output
└─────────────────────┘
```

## Key Data Structures

### PointerUsage
Tracks a single pointer variable (parameter or local) through a function body:
- Dereference count
- Write-through, aliasing, arithmetic flags
- Allocation/free status
- Whether it escapes (stored, returned, passed to function)

### FunctionInfo
Collected per function:
- Pointer parameters and local pointer variables
- Callees
- Flags: varargs, function pointers, void pointers, setjmp, signal handlers
- Classification result + applied rules or failure reasons

## Analysis Order

1. **ASTWalker** extracts `FunctionInfo` for every function definition in non-system headers
2. **CallGraphBuilder** constructs adjacency lists and detects cycles (recursive functions are immediately UNPROVEN)
3. **Topological sort** produces analysis order: callees before callers
4. **Analyzer** walks functions in order, trying each rule. First rule that proves safety wins.
5. **Reporter** formats results

## Rule Application

Rules are tried in order (1 through 5). The first rule that returns `proven=true` classifies the function as SAFE. If no rule proves safety, the function is UNPROVEN.

Before rules are checked, automatic UNPROVEN conditions are applied:
- Variadic functions
- Function pointer usage
- Void pointer usage
- setjmp/longjmp usage
- Signal handler installation

## Soundness Invariant

The tool must NEVER classify an unsafe function as SAFE. Each rule must be sound by construction — if in doubt, classify as UNPROVEN. This is enforced by testing against known-unsafe patterns.
