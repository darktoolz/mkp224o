#!/bin/bash
# Quick build and test script for mkp224o with optimizations

set -e  # Exit on error

echo "=== mkp224o Performance Optimization Build Script ==="
echo ""

# Check for required tools
echo "Checking dependencies..."
command -v gcc >/dev/null 2>&1 || { echo "ERROR: gcc not found"; exit 1; }
command -v autoconf >/dev/null 2>&1 || { echo "ERROR: autoconf not found"; exit 1; }
command -v make >/dev/null 2>&1 || { echo "ERROR: make not found"; exit 1; }

# Check for libsodium
if ! pkg-config --exists libsodium; then
    echo "WARNING: libsodium not found via pkg-config"
    echo "Make sure libsodium is installed"
fi

echo "All dependencies found!"
echo ""

# Generate configure script
echo "Running autogen.sh..."
./autogen.sh

echo ""
echo "Configuring with optimizations..."
echo "  - AMD64-51-30K ED25519 implementation"
echo "  - SIMD/AVX2 optimizations"
echo "  - 64-bit integer filters"
echo "  - Batch size: 4096"
echo ""

./configure \
    --enable-amd64-51-30k \
    --enable-simd \
    --enable-intfilter=64 \
    --enable-batchnum=4096

echo ""
echo "Building..."
make -j$(nproc)

echo ""
echo "=== Build Complete! ==="
echo ""

# Check if binary was created
if [ -f ./mkp224o ]; then
    echo "✓ mkp224o binary created successfully"
    echo ""
    echo "File info:"
    ls -lh ./mkp224o
    echo ""
    
    # Try to get version
    echo "Testing binary..."
    if ./mkp224o -h >/dev/null 2>&1; then
        echo "✓ Binary runs successfully"
    else
        echo "⚠ Binary may have issues, but was created"
    fi
    
    echo ""
    echo "=== Quick Test ==="
    echo "Running: ./mkp224o -s test"
    echo "(Press Ctrl+C after a few seconds to stop)"
    echo ""
    
    # Run a quick test
    timeout 5s ./mkp224o -s test || true
    
    echo ""
    echo "=== Build and Test Complete! ==="
    echo ""
    echo "Usage examples:"
    echo "  ./mkp224o -h                    # Show help"
    echo "  ./mkp224o -s test               # Generate addresses starting with 'test', show stats"
    echo "  ./mkp224o -d output test        # Save to 'output' directory"
    echo "  ./mkp224o -n 10 test            # Generate 10 addresses"
    echo ""
    echo "Look for these in output:"
    echo "  - 'bloom filter initialized' message (confirms Bloom filter)"
    echo "  - No 'AVX2 not supported' warning (confirms SIMD)"
    echo "  - Higher keys/sec rate (confirms optimizations working)"
    
else
    echo "✗ Error: mkp224o binary not found!"
    echo "Check the output above for compilation errors"
    exit 1
fi
