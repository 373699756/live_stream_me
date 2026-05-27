#!/bin/bash

# Simple build and run script for H264LiveStreamSource tests

echo "Building H264LiveStreamSource tests..."
echo "======================================"

# Create a simple test executable
g++ -std=c++11 -Wall -g -I.. -I../hisi_inc -I../3rdparty/include \
    -o test_h264 simple_test.cpp \
    -lpthread

if [ $? -eq 0 ]; then
    echo "Build successful!"
    echo ""
    echo "Running tests..."
    echo "================="
    ./test_h264
else
    echo "Build failed!"
    exit 1
fi