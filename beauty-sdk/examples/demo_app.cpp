/**
 * @file demo_app.cpp
 * @brief Beauty SDK 演示应用 - 模拟实时视频处理
 * 
 * 演示如何在类似直播或视频通话的场景中使用 SDK
 */

#include "beauty_sdk.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <cmath>

#ifdef _WIN32
#include <windows.h>
#define SLEEP_MS(ms) Sleep(ms)
#else
#include <unistd.h>
#define SLEEP_MS(ms) usleep((ms) * 1000)
#endif

// 模拟相机帧数据
void generate_camera_frame(uint8_t* data, int width, int height, int channels, int frame_num) {
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            int idx = (y * width + x) * channels;
            
            // 模拟一些动态变化
            float t = frame_num * 0.1f;
            uint8_t base = (uint8_t)(128 + 64 * sin(x * 0.1 + t));
            
            if (channels == 3 || channels == 4) {
                data[idx + 0] = base;              // B
                data[idx + 1] = base + 20;         // G
                data[idx + 2] = base + 40;         // R
                if (channels == 4) {
                    data[idx + 3] = 255;           // A
                }
            }
        }
    }
}

// 性能计时器
class Timer {
public:
    void start() {
#ifdef _WIN32
        QueryPerformanceCounter(&start_time);
#else
        clock_gettime(CLOCK_MONOTONIC, &start_time);
#endif
    }
    
    double elapsed_ms() {
#ifdef _WIN32
        LARGE_INTEGER end, freq;
        QueryPerformanceCounter(&end);
        QueryPerformanceFrequency(&freq);
        return (double)(end.QuadPart - start_time.QuadPart) * 1000.0 / freq.QuadPart;
#else
        struct timespec end;
        clock_gettime(CLOCK_MONOTONIC, &end);
        return (end.tv_sec - start_time.tv_sec) * 1000.0 + 
               (end.tv_nsec - start_time.tv_nsec) / 1000000.0;
#endif
    }
    
private:
#ifdef _WIN32
    LARGE_INTEGER start_time;
#else
    struct timespec start_time;
#endif
};

int main(int argc, char* argv[]) {
    printf("Beauty SDK Demo Application\n");
    printf("============================\n\n");
    
    // 打印版本
    printf("SDK Version: %s\n\n", beauty_get_version());
    
    // 初始化配置
    BeautyConfig config;
    memset(&config, 0, sizeof(config));
    config.max_width = 1920;
    config.max_height = 1080;
    config.enable_gpu = false;
    config.thread_count = 4;
    config.enable_log = true;
    
    BeautyHandle handle = beauty_init(&config);
    if (!handle) {
        printf("Failed to initialize SDK!\n");
        return -1;
    }
    
    // 初始美颜参数
    BeautyParams params;
    memset(&params, 0, sizeof(params));
    params.smooth_level = 0.5f;
    params.whitening_level = 0.3f;
    params.sharpen_level = 0.2f;
    params.filter_intensity = 0.1f;
    params.filter_type = 3;
    
    beauty_set_params(handle, &params);
    
    // 模拟视频流处理
    const int width = 640;
    const int height = 480;
    const int channels = 3;
    const int frame_size = width * height * channels;
    const int num_frames = 30;  // 模拟 30 帧
    
    uint8_t* frame_buffer = (uint8_t*)malloc(frame_size * 2);
    uint8_t* output_buffer = frame_buffer + frame_size;
    
    if (!frame_buffer) {
        printf("Failed to allocate memory!\n");
        beauty_destroy(handle);
        return -1;
    }
    
    printf("Simulating video stream processing...\n");
    printf("Resolution: %dx%d\n", width, height);
    printf("Frames: %d\n\n", num_frames);
    
    Timer timer;
    double total_time = 0.0;
    
    for (int i = 0; i < num_frames; ++i) {
        // 生成模拟相机帧
        generate_camera_frame(frame_buffer, width, height, channels, i);
        
        // 处理帧
        timer.start();
        int ret = beauty_process_frame(
            handle,
            frame_buffer,
            output_buffer,
            width,
            height,
            BEAUTY_FORMAT_BGR,
            NULL
        );
        double frame_time = timer.elapsed_ms();
        
        if (ret != BEAUTY_SUCCESS) {
            printf("Frame %d: Error processing frame (%d)\n", i, ret);
            continue;
        }
        
        total_time += frame_time;
        
        // 显示进度和性能
        double fps = 1000.0 / frame_time;
        printf("\rFrame %3d/%d - Time: %6.2f ms - FPS: %6.1f", 
               i + 1, num_frames, frame_time, fps);
        fflush(stdout);
        
        // 模拟实时延迟（假设 30fps）
        // SLEEP_MS(10);
    }
    
    printf("\n\n");
    
    // 性能统计
    double avg_time = total_time / num_frames;
    double avg_fps = 1000.0 / avg_time;
    
    printf("Performance Statistics:\n");
    printf("  Average processing time: %.2f ms\n", avg_time);
    printf("  Average FPS: %.1f\n", avg_fps);
    printf("  Total time: %.2f ms\n", total_time);
    
    // 演示动态调整参数
    printf("\nDemonstrating dynamic parameter adjustment...\n\n");
    
    float smooth_levels[] = {0.0f, 0.3f, 0.6f, 0.9f};
    
    for (int i = 0; i < 4; ++i) {
        params.smooth_level = smooth_levels[i];
        beauty_set_params(handle, &params);
        
        BeautyParams current;
        beauty_get_params(handle, &current);
        
        printf("Smooth level set to: %.1f (verified: %.1f)\n", 
               params.smooth_level, current.smooth_level);
        
        // 处理一帧
        generate_camera_frame(frame_buffer, width, height, channels, 100 + i);
        timer.start();
        beauty_process_frame(handle, frame_buffer, output_buffer, width, height, BEAUTY_FORMAT_BGR, NULL);
        double time = timer.elapsed_ms();
        
        printf("  Processing time: %.2f ms\n", time);
    }
    
    // 清理
    free(frame_buffer);
    beauty_destroy(handle);
    
    printf("\nDemo completed successfully!\n");
    printf("\nThis example demonstrates:\n");
    printf("  - SDK initialization and configuration\n");
    printf("  - Real-time frame processing\n");
    printf("  - Performance measurement\n");
    printf("  - Dynamic parameter adjustment\n");
    printf("  - Multiple beauty effects (smooth, whitening, sharpen, filter)\n");
    
    return 0;
}
