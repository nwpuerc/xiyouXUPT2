# Beauty SDK

一个轻量级、跨平台的美颜 SDK，可轻松集成到移动应用和桌面应用中。

## 功能特性

- **磨皮（皮肤平滑）**: 使用双边滤波算法，在平滑皮肤的同时保留边缘细节
- **美白**: 智能亮度提升和色调调整，让肤色更白皙自然
- **锐化**: USM 锐化算法，增强图像清晰度
- **滤镜效果**: 支持多种滤镜类型（暖色、冷色、自然）
- **多格式支持**: 支持 RGB、BGR、RGBA、BGRA、YUV NV21/NV12 等常见图像格式
- **跨平台**: 支持 Windows、Linux、macOS、iOS、Android

## 快速开始

### 构建要求

- CMake 3.10+
- C++11 兼容编译器
- (可选) OpenMP 用于并行加速
- (可选) ARM NEON 用于移动端优化

### 编译

```bash
# 创建构建目录
mkdir build && cd build

# 配置项目
cmake .. -DCMAKE_BUILD_TYPE=Release

# 编译
cmake --build .

# 安装（可选）
cmake --install . --prefix /usr/local
```

### 构建选项

| 选项 | 默认值 | 说明 |
|------|--------|------|
| `BUILD_SHARED_LIBS` | ON | 构建动态库 |
| `BUILD_EXAMPLES` | ON | 构建示例程序 |
| `BUILD_TESTS` | OFF | 构建测试 |
| `ENABLE_NEON` | OFF | 启用 ARM NEON 优化 |
| `ENABLE_OPENMP` | OFF | 启用 OpenMP 并行化 |

## API 使用示例

### 基本用法

```cpp
#include "beauty_sdk.h"

int main() {
    // 1. 配置 SDK
    BeautyConfig config = {};
    config.max_width = 1920;
    config.max_height = 1080;
    config.enable_log = true;
    
    // 2. 初始化
    BeautyHandle handle = beauty_init(&config);
    if (!handle) {
        return -1;
    }
    
    // 3. 设置美颜参数
    BeautyParams params = {};
    params.smooth_level = 0.6f;      // 磨皮强度 (0.0-1.0)
    params.whitening_level = 0.4f;   // 美白强度 (0.0-1.0)
    params.sharpen_level = 0.3f;     // 锐化强度 (0.0-1.0)
    params.filter_intensity = 0.2f;  // 滤镜强度 (0.0-1.0)
    params.filter_type = 3;          // 滤镜类型 (0:无，1:暖色，2:冷色，3:自然)
    
    beauty_set_params(handle, &params);
    
    // 4. 处理图像
    uint8_t* input_data = ...;  // 输入图像数据
    uint8_t* output_data = ...; // 输出图像数据
    int width = 640;
    int height = 480;
    
    int ret = beauty_process_frame(
        handle,
        input_data,
        output_data,
        width,
        height,
        BEAUTY_FORMAT_BGR,
        NULL  // 使用已设置的参数
    );
    
    // 5. 清理
    beauty_destroy(handle);
    
    return 0;
}
```

### 实时视频处理

```cpp
// 在视频回调中
void onVideoFrame(uint8_t* frame, int width, int height) {
    static BeautyHandle sdk = nullptr;
    
    if (!sdk) {
        BeautyConfig config = {};
        config.max_width = 1920;
        config.max_height = 1080;
        sdk = beauty_init(&config);
        
        BeautyParams params = {};
        params.smooth_level = 0.5f;
        params.whitening_level = 0.3f;
        beauty_set_params(sdk, &params);
    }
    
    // 处理帧（原地处理或复制到输出缓冲区）
    beauty_process_frame(
        sdk,
        frame,
        frame,  // 原地处理
        width,
        height,
        BEAUTY_FORMAT_NV21,  // Android 相机常用格式
        NULL
    );
}
```

## 参数说明

### BeautyParams

| 参数 | 范围 | 默认值 | 说明 |
|------|------|--------|------|
| `smooth_level` | 0.0-1.0 | 0.5 | 磨皮强度，值越大皮肤越光滑 |
| `whitening_level` | 0.0-1.0 | 0.3 | 美白强度，值越大肤色越白 |
| `sharpen_level` | 0.0-1.0 | 0.2 | 锐化强度，值越大图像越清晰 |
| `filter_intensity` | 0.0-1.0 | 0.0 | 滤镜强度 |
| `filter_type` | 0-3 | 0 | 滤镜类型：0=无，1=暖色，2=冷色，3=自然 |

### BeautyConfig

| 参数 | 类型 | 默认值 | 说明 |
|------|------|--------|------|
| `max_width` | int | 1920 | 最大处理宽度 |
| `max_height` | int | 1080 | 最大处理高度 |
| `enable_gpu` | bool | false | 是否启用 GPU 加速（预留） |
| `thread_count` | int | 4 | CPU 线程数 |
| `enable_log` | bool | true | 是否启用日志 |

## 支持的图像格式

- `BEAUTY_FORMAT_RGB`: RGB888
- `BEAUTY_FORMAT_BGR`: BGR888
- `BEAUTY_FORMAT_RGBA`: RGBA8888
- `BEAUTY_FORMAT_BGRA`: BGRA8888
- `BEAUTY_FORMAT_YUV_NV21`: YUV NV21 (Android)
- `BEAUTY_FORMAT_YUV_NV12`: YUV NV12 (iOS)

## 平台集成

### Android

```gradle
// 在 CMakeLists.txt 中
target_link_libraries(beauty_sdk log)
```

```java
// Java/Kotlin JNI 调用示例
public class BeautyProcessor {
    static {
        System.loadLibrary("beauty_sdk");
    }
    
    private long nativeHandle;
    
    public void init() {
        nativeHandle = nativeInit();
    }
    
    public byte[] processFrame(byte[] nv21Data, int width, int height) {
        byte[] output = new byte[nv21Data.length];
        nativeProcessFrame(nativeHandle, nv21Data, output, width, height);
        return output;
    }
    
    public void release() {
        nativeDestroy(nativeHandle);
    }
    
    private native long nativeInit();
    private native void nativeDestroy(long handle);
    private native int nativeProcessFrame(long handle, byte[] input, byte[] output, 
                                         int width, int height);
}
```

### iOS

```objc
// Objective-C 封装示例
@interface BeautyProcessor : NSObject
@property (nonatomic, assign) void* handle;
- (void)initWithConfig:(BeautyConfig)config;
- (NSData*)processFrame:(NSData*)inputData 
                  width:(int)width 
                 height:(int)height;
- (void)setParams:(BeautyParams)params;
@end
```

### Unity

```csharp
// C# P/Invoke 示例
public class BeautySDK : MonoBehaviour {
    [DllImport("beauty_sdk")]
    private static extern IntPtr beauty_init(ref BeautyConfig config);
    
    [DllImport("beauty_sdk")]
    private static extern int beauty_process_frame(
        IntPtr handle, 
        IntPtr inputData, 
        IntPtr outputData, 
        int width, 
        int height, 
        int format, 
        ref BeautyParams params);
    
    // ... 其他导入
}
```

## 性能优化建议

1. **分辨率选择**: 根据设备性能选择合适的处理分辨率
2. **参数调整**: 较低的设备使用较低的美颜强度
3. **缓存复用**: 重复使用 SDK 实例，避免频繁创建销毁
4. **异步处理**: 在后台线程处理美颜，避免阻塞 UI
5. **NEON 优化**: 在 ARM 设备上启用 NEON 编译选项

## 错误码

| 错误码 | 值 | 说明 |
|--------|-----|------|
| `BEAUTY_SUCCESS` | 0 | 成功 |
| `BEAUTY_ERROR_INVALID_HANDLE` | -1 | 无效的句柄 |
| `BEAUTY_ERROR_INVALID_PARAM` | -2 | 无效的参数 |
| `BEAUTY_ERROR_MEMORY` | -3 | 内存错误 |
| `BEAUTY_ERROR_UNSUPPORTED` | -4 | 不支持的操作 |
| `BEAUTY_ERROR_INIT_FAILED` | -5 | 初始化失败 |

## 许可证

MIT License

## 版本历史

### v1.0.0
- 初始版本
- 基础美颜功能（磨皮、美白、锐化、滤镜）
- 多格式支持
- 跨平台构建系统

## 联系方式

如有问题或建议，请提交 Issue。
