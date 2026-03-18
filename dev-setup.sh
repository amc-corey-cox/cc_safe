#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DEV_DIR="${SCRIPT_DIR}/dev"

CMAKE_VERSION="3.28.3"
LLVM_VERSION="18.1.8"

GTEST_VERSION="1.14.0"

CMAKE_URL="https://github.com/Kitware/CMake/releases/download/v${CMAKE_VERSION}/cmake-${CMAKE_VERSION}-linux-x86_64.tar.gz"
GTEST_URL="https://github.com/google/googletest/archive/refs/tags/v${GTEST_VERSION}.tar.gz"

# LLVM prebuilt binaries — try the standard naming conventions
LLVM_URLS=(
    "https://github.com/llvm/llvm-project/releases/download/llvmorg-${LLVM_VERSION}/LLVM-${LLVM_VERSION}-Linux-X64.tar.xz"
    "https://github.com/llvm/llvm-project/releases/download/llvmorg-${LLVM_VERSION}/clang+llvm-${LLVM_VERSION}-x86_64-linux-gnu-ubuntu-18.04.tar.xz"
    "https://github.com/llvm/llvm-project/releases/download/llvmorg-${LLVM_VERSION}/clang+llvm-${LLVM_VERSION}-x86_64-linux-gnu-ubuntu-22.04.tar.xz"
)

info()  { echo "==> $*"; }
error() { echo "ERROR: $*" >&2; exit 1; }

check_system_deps() {
    info "Checking system dependencies..."
    local missing=()
    command -v g++ >/dev/null 2>&1 || command -v clang++ >/dev/null 2>&1 || missing+=("C++17 compiler (g++ or clang++)")
    command -v make >/dev/null 2>&1 || missing+=("make")
    command -v curl >/dev/null 2>&1 || missing+=("curl")

    if [[ ${#missing[@]} -gt 0 ]]; then
        error "Missing system dependencies: ${missing[*]}"
    fi
    info "System dependencies OK"
}

download() {
    local url="$1" dest="$2"
    info "Downloading $(basename "$dest")..."
    curl -fSL --progress-bar "$url" -o "$dest"
}

setup_cmake() {
    local cmake_bin="${DEV_DIR}/cmake/bin/cmake"
    if [[ -x "$cmake_bin" ]]; then
        info "CMake already installed: $("$cmake_bin" --version | head -1)"
        return
    fi

    info "Installing CMake ${CMAKE_VERSION}..."
    local tarball="${DEV_DIR}/cmake.tar.gz"
    download "$CMAKE_URL" "$tarball"

    mkdir -p "${DEV_DIR}/cmake"
    tar xzf "$tarball" -C "${DEV_DIR}/cmake" --strip-components=1
    rm "$tarball"

    info "CMake installed: $("$cmake_bin" --version | head -1)"
}

setup_llvm() {
    # Check if already installed
    if [[ -d "${DEV_DIR}/llvm" && -f "${DEV_DIR}/llvm/bin/clang" ]]; then
        info "LLVM already installed"
        return
    fi

    info "Installing LLVM ${LLVM_VERSION}..."
    local tarball="${DEV_DIR}/llvm.tar.xz"
    local downloaded=false

    for url in "${LLVM_URLS[@]}"; do
        info "Trying: $(basename "$url")"
        if curl -fSL --progress-bar "$url" -o "$tarball" 2>/dev/null; then
            downloaded=true
            break
        fi
        info "  Not found, trying next..."
    done

    if [[ "$downloaded" != "true" ]]; then
        rm -f "$tarball"
        echo ""
        echo "Could not download LLVM ${LLVM_VERSION} prebuilt binaries."
        echo "Tried:"
        for url in "${LLVM_URLS[@]}"; do
            echo "  - $url"
        done
        echo ""
        echo "You can manually download from:"
        echo "  https://github.com/llvm/llvm-project/releases/tag/llvmorg-${LLVM_VERSION}"
        echo ""
        echo "Extract into: ${DEV_DIR}/llvm/"
        error "LLVM download failed"
    fi

    mkdir -p "${DEV_DIR}/llvm"
    info "Extracting LLVM (this takes a moment)..."
    tar xJf "$tarball" -C "${DEV_DIR}/llvm" --strip-components=1
    rm "$tarball"

    info "LLVM installed"
}

setup_gtest() {
    if [[ -f "${DEV_DIR}/gtest/CMakeLists.txt" ]]; then
        info "Google Test already installed"
        return
    fi

    info "Installing Google Test ${GTEST_VERSION}..."
    local tarball="${DEV_DIR}/gtest.tar.gz"
    download "$GTEST_URL" "$tarball"

    mkdir -p "${DEV_DIR}/gtest"
    tar xzf "$tarball" -C "${DEV_DIR}/gtest" --strip-components=1
    rm "$tarball"

    info "Google Test installed"
}

print_env() {
    echo ""
    info "Dev environment ready!"
    echo ""
    echo "Add to your shell or use in build commands:"
    echo "  export PATH=\"${DEV_DIR}/cmake/bin:\${PATH}\""
    echo "  export LLVM_DIR=\"${DEV_DIR}/llvm\""
    echo ""
    echo "Build with:"
    echo "  mkdir -p build && cd build"
    echo "  ${DEV_DIR}/cmake/bin/cmake -DLLVM_DIR=${DEV_DIR}/llvm/lib/cmake/llvm -DClang_DIR=${DEV_DIR}/llvm/lib/cmake/clang .."
    echo "  make -j\$(nproc)"
    echo ""
}

main() {
    info "Setting up csafe dev environment in ${DEV_DIR}"
    mkdir -p "$DEV_DIR"

    check_system_deps
    setup_cmake
    setup_llvm
    setup_gtest
    print_env
}

main "$@"
