# Build Instructions

## Prerequisites

- CMake 3.10 or higher
- C++11 compatible compiler (GCC 4.8+, Clang 3.3+, MSVC 2015+)
- (Optional) OpenMP for parallel processing
- (Optional) ARM NEON for mobile optimization

## Building on Linux/macOS

```bash
# Clone or navigate to the SDK directory
cd beauty-sdk

# Create build directory
mkdir build && cd build

# Configure with CMake
cmake .. -DCMAKE_BUILD_TYPE=Release

# Build
make -j4

# Run examples
./bin/beauty_example
./bin/beauty_demo
./bin/beauty_test

# Install (optional)
sudo make install
```

## Building on Windows

```cmd
# Using Visual Studio Developer Command Prompt
cd beauty-sdk
mkdir build
cd build

# Configure for Visual Studio
cmake .. -G "Visual Studio 17 2022" -A x64

# Build
cmake --build . --config Release

# Run examples
.\bin\Release\beauty_example.exe
```

Or using MinGW:

```bash
mkdir build && cd build
cmake .. -G "MinGW Makefiles"
mingw32-make -j4
```

## Building for Android

```bash
# Set up Android NDK
export ANDROID_NDK=/path/to/android-ndk

# Create toolchain file or use preset
cmake .. \
    -DCMAKE_TOOLCHAIN_FILE=$ANDROID_NDK/build/cmake/android.toolchain.cmake \
    -DANDROID_ABI=arm64-v8a \
    -DANDROID_PLATFORM=android-21 \
    -DCMAKE_BUILD_TYPE=Release

make -j4
```

## Building for iOS

```bash
# Using iOS toolchain
cmake .. \
    -DCMAKE_TOOLCHAIN_FILE=/path/to/ios.toolchain.cmake \
    -DIOS_PLATFORM=OS \
    -DCMAKE_BUILD_TYPE=Release

make -j4
```

## Build Options

| Option | Default | Description |
|--------|---------|-------------|
| `BUILD_SHARED_LIBS` | ON | Build shared library (.so/.dll/.dylib) |
| `BUILD_EXAMPLES` | ON | Build example programs |
| `BUILD_TESTS` | OFF | Build unit tests |
| `ENABLE_NEON` | OFF | Enable ARM NEON optimizations |
| `ENABLE_OPENMP` | OFF | Enable OpenMP parallelization |

Example with custom options:

```bash
cmake .. \
    -DBUILD_SHARED_LIBS=ON \
    -DBUILD_TESTS=ON \
    -DENABLE_NEON=ON \
    -DENABLE_OPENMP=ON
```

## Performance Tips

1. **Enable NEON for ARM devices**: Significantly faster on mobile devices
   ```bash
   cmake .. -DENABLE_NEON=ON
   ```

2. **Enable OpenMP for multi-core CPUs**: Better performance on desktop
   ```bash
   cmake .. -DENABLE_OPENMP=ON
   ```

3. **Use Release build**: Always use Release mode for production
   ```bash
   cmake .. -DCMAKE_BUILD_TYPE=Release
   ```

4. **Adjust resolution**: Process at lower resolution for real-time applications
   ```cpp
   config.max_width = 640;
   config.max_height = 480;
   ```

## Troubleshooting

### Compilation Errors

- **C++11 features not available**: Ensure your compiler supports C++11 and `-std=c++11` is set
- **Missing headers**: Check that all include paths are correctly configured

### Runtime Errors

- **Library not found**: Ensure the shared library is in your library path
  ```bash
  export LD_LIBRARY_PATH=/path/to/beauty-sdk/build/lib:$LD_LIBRARY_PATH
  ```

- **Slow performance**: Try enabling NEON or OpenMP, or reduce processing resolution

## Integration

### Using as a Library

After building, integrate into your project:

**CMake:**
```cmake
find_package(BeautySDK REQUIRED)
target_link_libraries(your_app PRIVATE BeautySDK::beauty_sdk)
```

**Manual:**
- Include: `/path/to/beauty-sdk/include`
- Library: `/path/to/beauty-sdk/lib/libbeauty_sdk.so`

### Android Integration

Add to your app's `CMakeLists.txt`:
```cmake
add_subdirectory(/path/to/beauty-sdk)
target_link_libraries(your_app beauty_sdk)
```

### iOS Integration

Drag the built framework or static library into your Xcode project.

## Testing

Run the test suite:

```bash
cd build
cmake .. -DBUILD_TESTS=ON
make
./bin/beauty_test
```

## Examples

The SDK includes two example programs:

1. **beauty_example**: Basic usage demonstration
2. **beauty_demo**: Real-time video processing simulation

Run them from the build directory:
```bash
./bin/beauty_example
./bin/beauty_demo
```
