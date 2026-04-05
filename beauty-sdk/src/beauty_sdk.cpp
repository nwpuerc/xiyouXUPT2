/**
 * @file beauty_sdk.cpp
 * @brief Beauty SDK 实现文件
 * 
 * 实现核心美颜算法，包括：
 * - 双边滤波磨皮
 * - 色彩调整美白
 * - USM 锐化
 * - 滤镜效果
 */

#include "beauty_sdk.h"
#include <cstring>
#include <cmath>
#include <algorithm>
#include <vector>

#ifdef __ANDROID__
#include <android/log.h>
#define LOG_TAG "BeautySDK"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)
#elif defined(__APPLE__)
#include <os/log.h>
#define LOGI(...) os_log(OS_LOG_DEFAULT, "BeautySDK: " __VA_ARGS__)
#define LOGE(...) os_log_error(OS_LOG_DEFAULT, "BeautySDK: " __VA_ARGS__)
#else
#include <cstdio>
#define LOGI(...) printf(__VA_ARGS__)
#define LOGE(...) fprintf(stderr, __VA_ARGS__)
#endif

#define SDK_VERSION "1.0.0"

/**
 * @brief SDK 内部实现类
 */
class BeautySDKImpl {
public:
    BeautyConfig config;
    BeautyParams params;
    bool initialized;
    
    BeautySDKImpl() : initialized(false) {
        memset(&config, 0, sizeof(config));
        memset(&params, 0, sizeof(params));
        params.smooth_level = 0.5f;
        params.whitening_level = 0.3f;
        params.sharpen_level = 0.2f;
        params.filter_intensity = 0.0f;
        params.filter_type = 0;
    }
    
    ~BeautySDKImpl() {
        initialized = false;
    }
    
    /**
     * @brief 双边滤波实现磨皮效果
     */
    void bilateralFilter(uint8_t* data, int width, int height, int channels, float sigma_s, float sigma_r) {
        std::vector<uint8_t> temp(width * height * channels);
        
        int radius = (int)(sigma_s * 2);
        if (radius < 1) radius = 1;
        if (radius > 15) radius = 15;
        
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                float total_weight = 0.0f;
                float r_sum = 0.0f, g_sum = 0.0f, b_sum = 0.0f;
                
                int center_idx = (y * width + x) * channels;
                uint8_t center_r = data[center_idx + 2];
                uint8_t center_g = data[center_idx + 1];
                uint8_t center_b = data[center_idx + 0];
                
                for (int ky = -radius; ky <= radius; ++ky) {
                    for (int kx = -radius; kx <= radius; ++kx) {
                        int nx = x + kx;
                        int ny = y + ky;
                        
                        if (nx >= 0 && nx < width && ny >= 0 && ny < height) {
                            int neighbor_idx = (ny * width + nx) * channels;
                            
                            float spatial_dist = (float)(kx * kx + ky * ky);
                            float color_dist = pow((float)data[neighbor_idx + 0] - center_b, 2) +
                                             pow((float)data[neighbor_idx + 1] - center_g, 2) +
                                             pow((float)data[neighbor_idx + 2] - center_r, 2);
                            
                            float weight = exp(-spatial_dist / (2 * sigma_s * sigma_s)) *
                                         exp(-color_dist / (2 * sigma_r * sigma_r));
                            
                            total_weight += weight;
                            r_sum += weight * data[neighbor_idx + 2];
                            g_sum += weight * data[neighbor_idx + 1];
                            b_sum += weight * data[neighbor_idx + 0];
                        }
                    }
                }
                
                if (total_weight > 0) {
                    temp[center_idx + 0] = (uint8_t)(b_sum / total_weight);
                    temp[center_idx + 1] = (uint8_t)(g_sum / total_weight);
                    temp[center_idx + 2] = (uint8_t)(r_sum / total_weight);
                    if (channels == 4) {
                        temp[center_idx + 3] = data[center_idx + 3];
                    }
                }
            }
        }
        
        memcpy(data, temp.data(), width * height * channels);
    }
    
    /**
     * @brief 美白处理 - 提升亮度和调整色相
     */
    void whitening(uint8_t* data, int width, int height, int channels, float level) {
        if (level <= 0.0f) return;
        
        float factor = 1.0f + level * 0.5f;
        float blend = level;
        
        for (int i = 0; i < width * height * channels; i += channels) {
            uint8_t b = data[i + 0];
            uint8_t g = data[i + 1];
            uint8_t r = data[i + 2];
            
            // 提升亮度
            float new_b = std::min(255.0f, b * factor);
            float new_g = std::min(255.0f, g * factor);
            float new_r = std::min(255.0f, r * factor);
            
            // 向冷色调微调（让皮肤更白皙）
            if (level > 0.3f) {
                new_b = std::min(255.0f, new_b + level * 10.0f);
                new_r = std::max(0.0f, new_r - level * 5.0f);
            }
            
            // 混合原始值
            data[i + 0] = (uint8_t)(b * (1 - blend) + new_b * blend);
            data[i + 1] = (uint8_t)(g * (1 - blend) + new_g * blend);
            data[i + 2] = (uint8_t)(r * (1 - blend) + new_r * blend);
        }
    }
    
    /**
     * @brief USM 锐化
     */
    void unsharpMask(uint8_t* data, int width, int height, int channels, float amount, float radius) {
        if (amount <= 0.0f) return;
        
        std::vector<float> blurred(width * height * channels);
        
        // 简单的高斯模糊
        int r = (int)radius;
        if (r < 1) r = 1;
        
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                for (int c = 0; c < 3; ++c) {
                    float sum = 0.0f;
                    float weight_sum = 0.0f;
                    
                    for (int ky = -r; ky <= r; ++ky) {
                        for (int kx = -r; kx <= r; ++kx) {
                            int nx = x + kx;
                            int ny = y + ky;
                            
                            if (nx >= 0 && nx < width && ny >= 0 && ny < height) {
                                int idx = (ny * width + nx) * channels + c;
                                float weight = exp(-(kx * kx + ky * ky) / (2.0f * r * r));
                                sum += data[idx] * weight;
                                weight_sum += weight;
                            }
                        }
                    }
                    
                    blurred[(y * width + x) * channels + c] = sum / weight_sum;
                }
            }
        }
        
        // 应用 USM
        for (int i = 0; i < width * height * channels; i += channels) {
            for (int c = 0; c < 3; ++c) {
                float original = data[i + c];
                float blurred_val = blurred[i + c];
                float sharpened = original + amount * (original - blurred_val);
                data[i + c] = (uint8_t)std::max(0.0f, std::min(255.0f, sharpened));
            }
        }
    }
    
    /**
     * @brief 应用滤镜效果
     */
    void applyFilter(uint8_t* data, int width, int height, int channels, int filter_type, float intensity) {
        if (intensity <= 0.0f || filter_type == 0) return;
        
        for (int i = 0; i < width * height * channels; i += channels) {
            float b = data[i + 0];
            float g = data[i + 1];
            float r = data[i + 2];
            
            switch (filter_type) {
                case 1: // 暖色滤镜
                    r = std::min(255.0f, r + 30 * intensity);
                    g = std::min(255.0f, g + 15 * intensity);
                    break;
                case 2: // 冷色滤镜
                    b = std::min(255.0f, b + 30 * intensity);
                    g = std::min(255.0f, g + 10 * intensity);
                    break;
                case 3: // 自然滤镜
                    r = std::min(255.0f, r + 10 * intensity);
                    g = std::min(255.0f, g + 10 * intensity);
                    b = std::min(255.0f, b + 10 * intensity);
                    break;
            }
            
            // 混合原始值
            data[i + 0] = (uint8_t)(data[i + 0] * (1 - intensity) + b * intensity);
            data[i + 1] = (uint8_t)(data[i + 1] * (1 - intensity) + g * intensity);
            data[i + 2] = (uint8_t)(data[i + 2] * (1 - intensity) + r * intensity);
        }
    }
    
    /**
     * @brief 转换 YUV 到 RGB
     */
    void yuvToRgb(const uint8_t* yuv_data, uint8_t* rgb_data, int width, int height, bool nv21) {
        int y_size = width * height;
        int uv_size = y_size / 2;
        
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                int y_idx = y * width + x;
                int uv_idx = y_size + (y / 2) * width + (x & ~1);
                
                uint8_t Y = yuv_data[y_idx];
                uint8_t U, V;
                
                if (nv21) {
                    // NV21: VU
                    U = yuv_data[uv_idx + 1];
                    V = yuv_data[uv_idx + 0];
                } else {
                    // NV12: UV
                    U = yuv_data[uv_idx + 0];
                    V = yuv_data[uv_idx + 1];
                }
                
                float Yf = Y;
                float Uf = U - 128;
                float Vf = V - 128;
                
                int rgb_idx = (y * width + x) * 3;
                rgb_data[rgb_idx + 0] = (uint8_t)std::max(0.0f, std::min(255.0f, Yf + 1.402f * Vf));
                rgb_data[rgb_idx + 1] = (uint8_t)std::max(0.0f, std::min(255.0f, Yf - 0.344f * Uf - 0.714f * Vf));
                rgb_data[rgb_idx + 2] = (uint8_t)std::max(0.0f, std::min(255.0f, Yf + 1.772f * Uf));
            }
        }
    }
};

// C API 实现
extern "C" {

BEAUTY_API BeautyHandle beauty_init(const BeautyConfig* config) {
    try {
        BeautySDKImpl* impl = new BeautySDKImpl();
        
        if (config) {
            impl->config = *config;
        } else {
            // 默认配置
            impl->config.max_width = 1920;
            impl->config.max_height = 1080;
            impl->config.enable_gpu = false;
            impl->config.thread_count = 4;
            impl->config.enable_log = true;
        }
        
        impl->initialized = true;
        
        if (impl->config.enable_log) {
            LOGI("Beauty SDK initialized successfully, version: %s\n", SDK_VERSION);
        }
        
        return (BeautyHandle)impl;
    } catch (...) {
        LOGE("Failed to initialize Beauty SDK\n");
        return nullptr;
    }
}

BEAUTY_API void beauty_destroy(BeautyHandle handle) {
    if (!handle) {
        LOGE("Invalid handle in beauty_destroy\n");
        return;
    }
    
    BeautySDKImpl* impl = (BeautySDKImpl*)handle;
    delete impl;
}

BEAUTY_API int beauty_process_frame(
    BeautyHandle handle,
    const uint8_t* input_data,
    uint8_t* output_data,
    int width,
    int height,
    BeautyImageFormat format,
    const BeautyParams* params
) {
    if (!handle) {
        LOGE("Invalid handle in beauty_process_frame\n");
        return BEAUTY_ERROR_INVALID_HANDLE;
    }
    
    if (!input_data || !output_data) {
        LOGE("Invalid data pointers\n");
        return BEAUTY_ERROR_INVALID_PARAM;
    }
    
    if (width <= 0 || height <= 0) {
        LOGE("Invalid image dimensions\n");
        return BEAUTY_ERROR_INVALID_PARAM;
    }
    
    BeautySDKImpl* impl = (BeautySDKImpl*)handle;
    
    // 如果提供了新参数，则更新
    BeautyParams current_params = impl->params;
    if (params) {
        current_params = *params;
    }
    
    int channels = 3;
    uint8_t* work_data = nullptr;
    std::vector<uint8_t> temp_buffer;
    
    // 处理不同格式
    if (format == BEAUTY_FORMAT_YUV_NV21 || format == BEAUTY_FORMAT_YUV_NV12) {
        // YUV 转 RGB
        temp_buffer.resize(width * height * 3);
        impl->yuvToRgb(input_data, temp_buffer.data(), width, height, format == BEAUTY_FORMAT_YUV_NV21);
        work_data = temp_buffer.data();
        channels = 3;
    } else {
        // RGB/BGR 格式
        if (format == BEAUTY_FORMAT_RGBA || format == BEAUTY_FORMAT_BGRA) {
            channels = 4;
        }
        
        // 复制输入数据到工作缓冲区
        temp_buffer.resize(width * height * channels);
        memcpy(temp_buffer.data(), input_data, width * height * channels);
        work_data = temp_buffer.data();
        
        // BGR 转 RGB
        if (format == BEAUTY_FORMAT_BGR || format == BEAUTY_FORMAT_BGRA) {
            for (int i = 0; i < width * height * channels; i += channels) {
                std::swap(work_data[i], work_data[i + 2]);
            }
        }
    }
    
    // 应用美颜效果
    
    // 1. 磨皮（双边滤波）
    if (current_params.smooth_level > 0.0f) {
        float sigma_s = 5.0f + current_params.smooth_level * 10.0f;
        float sigma_r = 30.0f + current_params.smooth_level * 50.0f;
        impl->bilateralFilter(work_data, width, height, channels, sigma_s, sigma_r);
    }
    
    // 2. 美白
    if (current_params.whitening_level > 0.0f) {
        impl->whitening(work_data, width, height, channels, current_params.whitening_level);
    }
    
    // 3. 锐化
    if (current_params.sharpen_level > 0.0f) {
        impl->unsharpMask(work_data, width, height, channels, current_params.sharpen_level, 1.5f);
    }
    
    // 4. 滤镜
    if (current_params.filter_intensity > 0.0f && current_params.filter_type != 0) {
        impl->applyFilter(work_data, width, height, channels, current_params.filter_type, current_params.filter_intensity);
    }
    
    // 输出结果
    if (format == BEAUTY_FORMAT_YUV_NV21 || format == BEAUTY_FORMAT_YUV_NV12) {
        // TODO: RGB 转 YUV
        memcpy(output_data, work_data, width * height * 3);
    } else {
        // BGR 输出
        if (format == BEAUTY_FORMAT_BGR || format == BEAUTY_FORMAT_BGRA) {
            for (int i = 0; i < width * height * channels; i += channels) {
                std::swap(work_data[i], work_data[i + 2]);
            }
        }
        memcpy(output_data, work_data, width * height * channels);
    }
    
    return BEAUTY_SUCCESS;
}

BEAUTY_API int beauty_set_params(BeautyHandle handle, const BeautyParams* params) {
    if (!handle) {
        return BEAUTY_ERROR_INVALID_HANDLE;
    }
    
    if (!params) {
        return BEAUTY_ERROR_INVALID_PARAM;
    }
    
    BeautySDKImpl* impl = (BeautySDKImpl*)handle;
    impl->params = *params;
    
    // 参数范围限制
    impl->params.smooth_level = std::max(0.0f, std::min(1.0f, impl->params.smooth_level));
    impl->params.whitening_level = std::max(0.0f, std::min(1.0f, impl->params.whitening_level));
    impl->params.sharpen_level = std::max(0.0f, std::min(1.0f, impl->params.sharpen_level));
    impl->params.filter_intensity = std::max(0.0f, std::min(1.0f, impl->params.filter_intensity));
    impl->params.filter_type = std::max(0, std::min(3, impl->params.filter_type));
    
    return BEAUTY_SUCCESS;
}

BEAUTY_API int beauty_get_params(BeautyHandle handle, BeautyParams* params) {
    if (!handle) {
        return BEAUTY_ERROR_INVALID_HANDLE;
    }
    
    if (!params) {
        return BEAUTY_ERROR_INVALID_PARAM;
    }
    
    BeautySDKImpl* impl = (BeautySDKImpl*)handle;
    *params = impl->params;
    
    return BEAUTY_SUCCESS;
}

BEAUTY_API const char* beauty_get_version(void) {
    return SDK_VERSION;
}

} // extern "C"
