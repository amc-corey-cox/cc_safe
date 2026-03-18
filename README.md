# csafe — A Deterministic Memory Safety Analyzer for C

csafe is a Clang-based static analysis tool that deterministically classifies C code constructs as **provably memory-safe** or **unproven**. It works bottom-up from leaf functions through the callgraph, applying a set of deterministic classification rules.

**Key properties:**
- **Sound, not complete.** csafe will never call something safe that isn't. It can fail to prove something safe that actually is. Unsoundness is a bug. Incompleteness is a to-do item.
- **Deterministic.** No randomness, no ML inference, no heuristics. Same input, same output, every time.
- **Bottom-up.** Leaf functions are proven safe first, then safety propagates upward through the callgraph.

## Quick Start

### System Requirements

- C++17 compiler (g++ or clang++)
- make
- curl

### Setup

```bash
# Download and install dev toolchain (CMake + LLVM 18) locally
./dev-setup.sh

# Build
mkdir -p build && cd build
../dev/cmake/bin/cmake \
  -DLLVM_DIR=../dev/llvm/lib/cmake/llvm \
  -DClang_DIR=../dev/llvm/lib/cmake/clang \
  ..
make -j$(nproc)
```

### Usage

```bash
# Analyze C source files
./csafe path/to/file.c -- -std=c11

# JSON output
./csafe path/to/file.c --json=report.json -- -std=c11

# Quiet mode (JSON only, no text report)
./csafe path/to/file.c --json=report.json --quiet -- -std=c11
```

### Run Tests

```bash
cd build
ctest --output-on-failure
```

## Classification Rules

csafe applies these rules bottom-up through the callgraph:

| Rule | Name | Description |
|------|------|-------------|
| 1 | `no-pointers` | Function uses no pointers at all — trivially safe |
| 2 | `single-deref-readonly` | Pointer parameters dereferenced at most once, read-only, no aliasing |
| 3 | `bounded-array` | Array access provably bounded by a size co-parameter |
| 4 | `stack-local-lifecycle` | Pointer allocated and freed within the same function, never escapes |
| 5 | `callee-propagation` | All callees are proven safe — safety propagates upward |

A function is **SAFE** only if at least one rule proves it safe. If no rule can prove safety, the function is **UNPROVEN**.

## Output

csafe produces both human-readable text and JSON reports:

- Per-function classification (SAFE or UNPROVEN)
- Which rules were applied (for safe functions)
- Why proof failed (for unproven functions), with specific pointer names and reasons
- Summary statistics and per-file breakdown

## Design Philosophy

The checker report is the product. csafe doesn't fix or annotate code — it classifies. An overly conservative tool that only proves 10% of functions safe but is RIGHT about that 10% is infinitely more valuable than a tool that claims 90% is safe but is wrong about some of it.

## License

MIT
