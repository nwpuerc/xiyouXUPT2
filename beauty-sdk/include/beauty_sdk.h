/**
 * @file beauty_sdk.h
 * @brief Beauty SDK 头文件 - 提供美颜功能的核心接口
 * 
 * 该SDK提供以下美颜功能：
 * - 磨皮（皮肤平滑）
 * - 美白
 * - 锐化
 * - 滤镜效果
 * 
 * @version 1.0.0
 * @date 2024
 */

#ifndef BEAUTY_SDK_H
#define BEAUTY_SDK_H

#ifdef __cplusplus
extern "C" {
#endif

/* 导出宏定义，用于动态库导入导出 */
#if defined(_WIN32) || defined(__CYGWIN__)
    #ifdef BEAUTY_SDK_EXPORTS
        #define BEAUTY_API __declspec(dllexport)
    #else
        #define BEAUTY_API __declspec(dllimport)
    #endif
#else
    #if __GNUC__ >= 4
        #define BEAUTY_API __attribute__((visibility("default")))
    #else
        #define BEAUTY_API
    #endif
#endif

#include <stdint.h>
#include <stdbool.h>

/**
 * @brief 图像数据格式枚举
 */
typedef enum {
    BEAUTY_FORMAT_RGB = 0,      ///< RGB888 格式
    BEAUTY_FORMAT_BGR = 1,      ///< BGR888 格式
    BEAUTY_FORMAT_RGBA = 2,     ///< RGBA8888 格式
    BEAUTY_FORMAT_BGRA = 3,     ///< BGRA8888 格式
    BEAUTY_FORMAT_YUV_NV21 = 4, ///< YUV NV21 格式 (Android 常用)
    BEAUTY_FORMAT_YUV_NV12 = 5  ///< YUV NV12 格式 (iOS 常用)
} BeautyImageFormat;

/**
 * @brief 美颜参数结构体
 */
typedef struct {
    float smooth_level;   ///< 磨皮强度 (0.0 - 1.0)
    float whitening_level; ///< 美白强度 (0.0 - 1.0)
    float sharpen_level;   ///< 锐化强度 (0.0 - 1.0)
    float filter_intensity; ///< 滤镜强度 (0.0 - 1.0)
    int filter_type;       ///< 滤镜类型 (0: 无, 1: 暖色, 2: 冷色, 3: 自然)
} BeautyParams;

/**
 * @brief SDK 配置结构体
 */
typedef struct {
    int max_width;          ///< 最大处理宽度
    int max_height;         ///< 最大处理高度
    bool enable_gpu;        ///< 是否启用 GPU 加速
    int thread_count;       ///< CPU 线程数
    bool enable_log;        ///< 是否启用日志
} BeautyConfig;

/**
 * @brief SDK 句柄类型
 */
typedef void* BeautyHandle;

/**
 * @brief 初始化 SDK
 * 
 * @param config 配置参数
 * @return BeautyHandle SDK 句柄，失败返回 NULL
 */
BEAUTY_API BeautyHandle beauty_init(const BeautyConfig* config);

/**
 * @brief 销毁 SDK 实例
 * 
 * @param handle SDK 句柄
 */
BEAUTY_API void beauty_destroy(BeautyHandle handle);

/**
 * @brief 处理单帧图像
 * 
 * @param handle SDK 句柄
 * @param input_data 输入图像数据指针
 * @param output_data 输出图像数据指针
 * @param width 图像宽度
 * @param height 图像高度
 * @param format 图像格式
 * @param params 美颜参数
 * @return 0: 成功, 其他: 错误码
 */
BEAUTY_API int beauty_process_frame(
    BeautyHandle handle,
    const uint8_t* input_data,
    uint8_t* output_data,
    int width,
    int height,
    BeautyImageFormat format,
    const BeautyParams* params
);

/**
 * @brief 设置美颜参数
 * 
 * @param handle SDK 句柄
 * @param params 新的美颜参数
 * @return 0: 成功, 其他: 错误码
 */
BEAUTY_API int beauty_set_params(BeautyHandle handle, const BeautyParams* params);

/**
 * @brief 获取当前美颜参数
 * 
 * @param handle SDK 句柄
 * @param params 输出参数结构体
 * @return 0: 成功, 其他: 错误码
 */
BEAUTY_API int beauty_get_params(BeautyHandle handle, BeautyParams* params);

/**
 * @brief 获取 SDK 版本信息
 * 
 * @return 版本字符串
 */
BEAUTY_API const char* beauty_get_version(void);

/**
 * @brief 错误码定义
 */
#define BEAUTY_SUCCESS              0
#define BEAUTY_ERROR_INVALID_HANDLE -1
#define BEAUTY_ERROR_INVALID_PARAM  -2
#define BEAUTY_ERROR_MEMORY         -3
#define BEAUTY_ERROR_UNSUPPORTED    -4
#define BEAUTY_ERROR_INIT_FAILED    -5

#ifdef __cplusplus
}
#endif

#endif /* BEAUTY_SDK_H */
