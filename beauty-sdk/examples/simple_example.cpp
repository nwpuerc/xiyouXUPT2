/**
 * @file simple_example.cpp
 * @brief Beauty SDK 简单使用示例
 * 
 * 演示如何使用 Beauty SDK 进行基本的美颜处理
 */

#include "beauty_sdk.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// 创建一个简单的测试图像（红色渐变）
void create_test_image(uint8_t* data, int width, int height, int channels) {
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            int idx = (y * width + x) * channels;
            
            // 创建渐变效果
            uint8_t r = (uint8_t)(255 * x / width);
            uint8_t g = (uint8_t)(255 * y / height);
            uint8_t b = 128;
            
            if (channels == 3 || channels == 4) {
                data[idx + 0] = b;  // B
                data[idx + 1] = g;  // G
                data[idx + 2] = r;  // R
                if (channels == 4) {
                    data[idx + 3] = 255;  // A
                }
            }
        }
    }
}

int main(int argc, char* argv[]) {
    printf("Beauty SDK Simple Example\n");
    printf("=========================\n\n");
    
    // 打印版本信息
    const char* version = beauty_get_version();
    printf("SDK Version: %s\n\n", version);
    
    // 配置 SDK
    BeautyConfig config;
    memset(&config, 0, sizeof(config));
    config.max_width = 1920;
    config.max_height = 1080;
    config.enable_gpu = false;
    config.thread_count = 4;
    config.enable_log = true;
    
    // 初始化 SDK
    BeautyHandle handle = beauty_init(&config);
    if (!handle) {
        printf("Failed to initialize Beauty SDK!\n");
        return -1;
    }
    printf("SDK initialized successfully.\n\n");
    
    // 设置美颜参数
    BeautyParams params;
    memset(&params, 0, sizeof(params));
    params.smooth_level = 0.6f;      // 磨皮强度 60%
    params.whitening_level = 0.4f;   // 美白强度 40%
    params.sharpen_level = 0.3f;     // 锐化强度 30%
    params.filter_intensity = 0.2f;  // 滤镜强度 20%
    params.filter_type = 3;          // 自然滤镜
    
    int ret = beauty_set_params(handle, &params);
    if (ret != BEAUTY_SUCCESS) {
        printf("Failed to set parameters!\n");
        beauty_destroy(handle);
        return -1;
    }
    printf("Parameters set:\n");
    printf("  Smooth level: %.2f\n", params.smooth_level);
    printf("  Whitening level: %.2f\n", params.whitening_level);
    printf("  Sharpen level: %.2f\n", params.sharpen_level);
    printf("  Filter intensity: %.2f\n", params.filter_intensity);
    printf("  Filter type: %d\n\n", params.filter_type);
    
    // 创建测试图像
    int width = 640;
    int height = 480;
    int channels = 3;
    int size = width * height * channels;
    
    uint8_t* input_data = (uint8_t*)malloc(size);
    uint8_t* output_data = (uint8_t*)malloc(size);
    
    if (!input_data || !output_data) {
        printf("Failed to allocate memory!\n");
        beauty_destroy(handle);
        return -1;
    }
    
    // 创建测试图像
    create_test_image(input_data, width, height, channels);
    printf("Test image created: %dx%d\n\n", width, height);
    
    // 处理图像
    printf("Processing image...\n");
    ret = beauty_process_frame(
        handle,
        input_data,
        output_data,
        width,
        height,
        BEAUTY_FORMAT_BGR,
        NULL  // 使用已设置的参数
    );
    
    if (ret == BEAUTY_SUCCESS) {
        printf("Image processed successfully!\n\n");
        
        // 验证输出数据有变化
        int changed_pixels = 0;
        for (int i = 0; i < size; ++i) {
            if (input_data[i] != output_data[i]) {
                changed_pixels++;
            }
        }
        printf("Changed pixels: %d / %d (%.2f%%)\n", 
               changed_pixels, size, 100.0 * changed_pixels / size);
    } else {
        printf("Failed to process image! Error code: %d\n", ret);
    }
    
    // 获取当前参数
    BeautyParams current_params;
    ret = beauty_get_params(handle, &current_params);
    if (ret == BEAUTY_SUCCESS) {
        printf("\nCurrent parameters:\n");
        printf("  Smooth level: %.2f\n", current_params.smooth_level);
        printf("  Whitening level: %.2f\n", current_params.whitening_level);
        printf("  Sharpen level: %.2f\n", current_params.sharpen_level);
        printf("  Filter intensity: %.2f\n", current_params.filter_intensity);
        printf("  Filter type: %d\n", current_params.filter_type);
    }
    
    // 清理
    free(input_data);
    free(output_data);
    beauty_destroy(handle);
    
    printf("\nExample completed successfully!\n");
    return 0;
}
