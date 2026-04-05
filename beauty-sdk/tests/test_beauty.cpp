/**
 * @file test_beauty.cpp
 * @brief Beauty SDK 单元测试
 */

#include "beauty_sdk.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <ctime>

// 测试计数器
static int tests_passed = 0;
static int tests_failed = 0;

#define TEST_ASSERT(condition, message) \
    do { \
        if (condition) { \
            printf("  ✓ %s\n", message); \
            tests_passed++; \
        } else { \
            printf("  ✗ FAILED: %s\n", message); \
            tests_failed++; \
        } \
    } while(0)

// 创建测试图像
void create_test_image(uint8_t* data, int width, int height, int channels) {
    for (int i = 0; i < width * height * channels; ++i) {
        data[i] = (uint8_t)(i % 256);
    }
}

// 测试 1: 版本信息
void test_version() {
    printf("Test: Version Information\n");
    const char* version = beauty_get_version();
    TEST_ASSERT(version != NULL, "Version string is not NULL");
    TEST_ASSERT(strlen(version) > 0, "Version string is not empty");
    printf("  Version: %s\n\n", version);
}

// 测试 2: SDK 初始化
void test_initialization() {
    printf("Test: SDK Initialization\n");
    
    // 测试 NULL 配置
    BeautyHandle handle1 = beauty_init(NULL);
    TEST_ASSERT(handle1 != NULL, "Initialize with NULL config");
    beauty_destroy(handle1);
    
    // 测试有效配置
    BeautyConfig config;
    memset(&config, 0, sizeof(config));
    config.max_width = 1920;
    config.max_height = 1080;
    config.enable_log = false;
    
    BeautyHandle handle2 = beauty_init(&config);
    TEST_ASSERT(handle2 != NULL, "Initialize with valid config");
    beauty_destroy(handle2);
    
    printf("\n");
}

// 测试 3: 参数设置和获取
void test_parameters() {
    printf("Test: Parameter Setting and Getting\n");
    
    BeautyConfig config = {};
    config.enable_log = false;
    BeautyHandle handle = beauty_init(&config);
    TEST_ASSERT(handle != NULL, "SDK initialization");
    
    // 设置参数
    BeautyParams params;
    memset(&params, 0, sizeof(params));
    params.smooth_level = 0.7f;
    params.whitening_level = 0.5f;
    params.sharpen_level = 0.4f;
    params.filter_intensity = 0.3f;
    params.filter_type = 2;
    
    int ret = beauty_set_params(handle, &params);
    TEST_ASSERT(ret == BEAUTY_SUCCESS, "Set parameters");
    
    // 获取参数
    BeautyParams retrieved;
    ret = beauty_get_params(handle, &retrieved);
    TEST_ASSERT(ret == BEAUTY_SUCCESS, "Get parameters");
    TEST_ASSERT(retrieved.smooth_level == 0.7f, "Smooth level matches");
    TEST_ASSERT(retrieved.whitening_level == 0.5f, "Whitening level matches");
    TEST_ASSERT(retrieved.sharpen_level == 0.4f, "Sharpen level matches");
    TEST_ASSERT(retrieved.filter_intensity == 0.3f, "Filter intensity matches");
    TEST_ASSERT(retrieved.filter_type == 2, "Filter type matches");
    
    // 测试参数范围限制
    BeautyParams out_of_range;
    memset(&out_of_range, 0, sizeof(out_of_range));
    out_of_range.smooth_level = 1.5f;  // 超出范围
    out_of_range.whitening_level = -0.5f;  // 负值
    
    ret = beauty_set_params(handle, &out_of_range);
    TEST_ASSERT(ret == BEAUTY_SUCCESS, "Set out-of-range parameters");
    
    BeautyParams clamped;
    beauty_get_params(handle, &clamped);
    TEST_ASSERT(clamped.smooth_level >= 0.0f && clamped.smooth_level <= 1.0f, 
                "Smooth level clamped to valid range");
    TEST_ASSERT(clamped.whitening_level >= 0.0f && clamped.whitening_level <= 1.0f, 
                "Whitening level clamped to valid range");
    
    beauty_destroy(handle);
    printf("\n");
}

// 测试 4: 图像处理 - RGB 格式
void test_image_processing_rgb() {
    printf("Test: Image Processing (RGB Format)\n");
    
    BeautyConfig config = {};
    config.enable_log = false;
    BeautyHandle handle = beauty_init(&config);
    TEST_ASSERT(handle != NULL, "SDK initialization");
    
    BeautyParams params = {};
    params.smooth_level = 0.5f;
    params.whitening_level = 0.3f;
    params.sharpen_level = 0.2f;
    beauty_set_params(handle, &params);
    
    int width = 64;
    int height = 64;
    int channels = 3;
    int size = width * height * channels;
    
    uint8_t* input = (uint8_t*)malloc(size);
    uint8_t* output = (uint8_t*)malloc(size);
    TEST_ASSERT(input != NULL && output != NULL, "Memory allocation");
    
    create_test_image(input, width, height, channels);
    
    // 测试 RGB 格式
    int ret = beauty_process_frame(handle, input, output, width, height, 
                                   BEAUTY_FORMAT_RGB, NULL);
    TEST_ASSERT(ret == BEAUTY_SUCCESS, "Process RGB image");
    
    // 验证输出有变化
    int changed = 0;
    for (int i = 0; i < size; ++i) {
        if (input[i] != output[i]) changed++;
    }
    TEST_ASSERT(changed > 0, "Output differs from input");
    
    // 测试 RGBA 格式
    int channels_rgba = 4;
    int size_rgba = width * height * channels_rgba;
    uint8_t* input_rgba = (uint8_t*)malloc(size_rgba);
    uint8_t* output_rgba = (uint8_t*)malloc(size_rgba);
    
    create_test_image(input_rgba, width, height, channels_rgba);
    ret = beauty_process_frame(handle, input_rgba, output_rgba, width, height,
                               BEAUTY_FORMAT_RGBA, NULL);
    TEST_ASSERT(ret == BEAUTY_SUCCESS, "Process RGBA image");
    
    free(input);
    free(output);
    free(input_rgba);
    free(output_rgba);
    beauty_destroy(handle);
    printf("\n");
}

// 测试 5: 图像处理 - BGR 格式
void test_image_processing_bgr() {
    printf("Test: Image Processing (BGR Format)\n");
    
    BeautyConfig config = {};
    config.enable_log = false;
    BeautyHandle handle = beauty_init(&config);
    
    int width = 32;
    int height = 32;
    int channels = 3;
    int size = width * height * channels;
    
    uint8_t* input = (uint8_t*)malloc(size);
    uint8_t* output = (uint8_t*)malloc(size);
    
    create_test_image(input, width, height, channels);
    
    int ret = beauty_process_frame(handle, input, output, width, height,
                                   BEAUTY_FORMAT_BGR, NULL);
    TEST_ASSERT(ret == BEAUTY_SUCCESS, "Process BGR image");
    
    free(input);
    free(output);
    beauty_destroy(handle);
    printf("\n");
}

// 测试 6: 错误处理
void test_error_handling() {
    printf("Test: Error Handling\n");
    
    // 测试 NULL 句柄
    int ret = beauty_process_frame(NULL, NULL, NULL, 0, 0, BEAUTY_FORMAT_RGB, NULL);
    TEST_ASSERT(ret == BEAUTY_ERROR_INVALID_HANDLE, "NULL handle returns error");
    
    ret = beauty_set_params(NULL, NULL);
    TEST_ASSERT(ret == BEAUTY_ERROR_INVALID_HANDLE, "NULL handle in set_params");
    
    ret = beauty_get_params(NULL, NULL);
    TEST_ASSERT(ret == BEAUTY_ERROR_INVALID_HANDLE, "NULL handle in get_params");
    
    // 测试 NULL 数据指针
    BeautyConfig config = {};
    config.enable_log = false;
    BeautyHandle handle = beauty_init(&config);
    
    ret = beauty_process_frame(handle, NULL, NULL, 64, 64, BEAUTY_FORMAT_RGB, NULL);
    TEST_ASSERT(ret == BEAUTY_ERROR_INVALID_PARAM, "NULL data pointer returns error");
    
    ret = beauty_set_params(handle, NULL);
    TEST_ASSERT(ret == BEAUTY_ERROR_INVALID_PARAM, "NULL params in set_params");
    
    ret = beauty_get_params(handle, NULL);
    TEST_ASSERT(ret == BEAUTY_ERROR_INVALID_PARAM, "NULL params in get_params");
    
    // 测试无效尺寸
    uint8_t dummy[100];
    ret = beauty_process_frame(handle, dummy, dummy, 0, 0, BEAUTY_FORMAT_RGB, NULL);
    TEST_ASSERT(ret == BEAUTY_ERROR_INVALID_PARAM, "Zero dimensions return error");
    
    beauty_destroy(handle);
    printf("\n");
}

// 测试 7: 性能基准测试
void test_performance() {
    printf("Test: Performance Benchmark\n");
    
    BeautyConfig config = {};
    config.enable_log = false;
    BeautyHandle handle = beauty_init(&config);
    
    BeautyParams params = {};
    params.smooth_level = 0.5f;
    params.whitening_level = 0.3f;
    beauty_set_params(handle, &params);
    
    int widths[] = {320, 640, 1280};
    int heights[] = {240, 480, 720};
    
    for (int i = 0; i < 3; ++i) {
        int w = widths[i];
        int h = heights[i];
        int size = w * h * 3;
        
        uint8_t* input = (uint8_t*)malloc(size);
        uint8_t* output = (uint8_t*)malloc(size);
        create_test_image(input, w, h, 3);
        
        // 简单计时
        clock_t start = clock();
        int iterations = 10;
        for (int j = 0; j < iterations; ++j) {
            beauty_process_frame(handle, input, output, w, h, BEAUTY_FORMAT_RGB, NULL);
        }
        clock_t end = clock();
        
        double elapsed = (double)(end - start) / CLOCKS_PER_SEC * 1000.0 / iterations;
        printf("  %dx%d: %.2f ms/frame (%.1f FPS)\n", 
               w, h, elapsed, 1000.0 / elapsed);
        
        free(input);
        free(output);
    }
    
    beauty_destroy(handle);
    printf("\n");
}

int main() {
    printf("Beauty SDK Unit Tests\n");
    printf("=====================\n\n");
    
    test_version();
    test_initialization();
    test_parameters();
    test_image_processing_rgb();
    test_image_processing_bgr();
    test_error_handling();
    test_performance();
    
    printf("=====================\n");
    printf("Tests Passed: %d\n", tests_passed);
    printf("Tests Failed: %d\n", tests_failed);
    printf("=====================\n");
    
    return tests_failed > 0 ? 1 : 0;
}
