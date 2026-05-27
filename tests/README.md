# H264LiveStreamSource Unit Tests

This directory contains unit tests for the `H264LiveStreamSource` class from the hisi_live555 project.

## Test Files

1. **H264LiveStreamSourceTest.cpp** - Comprehensive Google Test/GMock based tests
   - Requires Google Test and GMock libraries
   - Tests the full functionality including mocking of dependencies

2. **simple_test.cpp** - Standalone minimal tests
   - Self-contained with simple test framework
   - Tests core algorithms without external dependencies
   - Easier to compile and run

## Running the Tests

### Option 1: Simple Tests (Recommended)

The simple tests don't require any external libraries and test the core functionality:

```bash
# On Linux/Mac
cd tests
chmod +x build_and_run.sh
./build_and_run.sh

# On Windows
cd tests
build_and_run.bat
```

### Option 2: Google Test Based Tests

If you have Google Test installed, you can run the comprehensive tests:

```bash
# Build with gtest
g++ -std=c++11 -Wall -g -I.. -I../hisi_inc -I../3rdparty/include \
    -o test_h264_gtest H264LiveStreamSourceTest.cpp \
    -lgtest -lgtest_main -lgmock -lpthread

# Run tests
./test_h264_gtest
```

## Test Coverage

The tests cover the following functionality of `H264LiveStreamSource`:

### Core Algorithms Tested:
1. **SPS/PPS Extraction** - Tests extraction of Sequence Parameter Set and Picture Parameter Set from H.264 streams
2. **Start Code Detection** - Tests detection of both 3-byte (00 00 01) and 4-byte (00 00 00 01) start codes
3. **Queue Management** - Tests frame queue with size limit (120 frames)
4. **IDR Frame Handling** - Tests that SPS/PPS are only extracted from IDR frames
5. **NAL Unit Type Filtering** - Tests that only SPS (type 7) and PPS (type 8) NAL units are extracted
6. **Memory Management** - Tests proper creation and destruction of objects
7. **Error Handling** - Tests handling of edge cases (empty data, no start codes)

### Test Cases:
1. `SpsPpsExtraction` - Extract SPS/PPS from IDR frame
2. `NoSpsPpsFromNonIDR` - Verify SPS/PPS not extracted from non-IDR frames
3. `QueueSizeLimit` - Test queue overflow protection (120 frame limit)
4. `StartCodeDetection` - Test both 3-byte and 4-byte start code detection
5. `EmptyDataHandling` - Test handling of empty input data
6. `NalTypeFiltering` - Test filtering of non-SPS/PPS NAL units
7. `DataPreservation` - Test data integrity in queue
8. `IdrFlagHandling` - Test IDR flag behavior
9. `MemoryManagement` - Test creation/destruction cycles
10. `NoStartCodes` - Test handling of data without start codes

## Integration with Project

These tests are designed to be independent of the main project build system. They focus on testing the core algorithms without requiring the full embedded toolchain or live555 dependencies.

### Key Design Decisions:

1. **Minimal Dependencies** - The simple tests use only standard C++ libraries
2. **Mocking** - Simple mocks replace complex dependencies (UsageEnvironment, TaskScheduler)
3. **Algorithm Focus** - Tests focus on the core H.264 parsing algorithms
4. **Portability** - Works on both Windows and Linux systems

## Adding New Tests

To add a new test case to the simple test framework:

1. Add a new test function using the `TEST` macro:
   ```cpp
   TEST(NewTestName) {
       // Test code here
       ASSERT(condition);
   }
   ```

2. Call the test in `main()`:
   ```cpp
   RUN_TEST(NewTestName);
   ```

## Notes

- The tests assume H.264 Annex-B format (with start codes)
- SPS NAL units have type 7 (0x67 & 0x1F = 7)
- PPS NAL units have type 8 (0x68 & 0x1F = 8)
- IDR frames have slice type 5 or indicate I-frames
- Queue size is limited to 120 frames to prevent memory overflow