#ifndef _DIP_DEF_H_
#define _DIP_DEF_H_

#ifdef __cplusplus
extern "C" {
#endif
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
// 编译器按字节对齐属性
#if defined(__CC_ARM)
#define ALIGNED(n) __attribute__((aligned(n)))
#elif defined(__CLANG_ARM)
#define ALIGNED(n) __attribute__((aligned(n)))
#elif defined(__IAR_SYSTEMS_ICC__)
#define ALIGNED(n) __ALIGNED(n)
#elif defined(__GNUC__)
#define ALIGNED(n) __attribute__((aligned(n)))
#elif defined(_MSC_VER)
#define ALIGNED(n) __declspec(align(n))
#else
#error "Unsupported compiler"
#endif

// SIMD平台检测
#if defined(__ARM_NEON) || defined(__ARM_NEON__)
#define SIMD_ALIGNMENT 16
#elif defined(__AVX2__)
#define SIMD_ALIGNMENT 32
#elif defined(__SSE2__)
#define SIMD_ALIGNMENT 16
#elif defined(__LP64__) || defined(_LP64) || defined(__64BIT__)
#define SIMD_ALIGNMENT 16
#else
#define SIMD_ALIGNMENT 8
#endif

// 将SIMD_ALIGNMENT所需的对齐字节数换为ALIGNMENT，增强阅读性
#define ALIGNMENT (SIMD_ALIGNMENT)

// 字节对齐内存分配
#define DIP_align_malloc _aligned_malloc
// 释放字节对齐内存
#define DIP_align_free _aligned_free

// 二值颜色
#define WHITE_BIN 0xFF // 白色
#define BLACK_BIN 0x00 // 黑色

// img_bool
typedef bool img_bool;
#define img_true 1
#define img_false 0
// 图像格式定义
typedef enum {
    IMG_FMT_GRAY8 = 1,
    IMG_FMT_BIN = 1,
    IMG_FMT_YUYV = 2, // yuv422等同于ycbcr422
    IMG_FMT_RGB565 = 2
} PixelFormat;
// 位图颜色反转
typedef enum { IMG_NOINVERT = 0, IMG_INVERT = 1 } colorInvert;
// 图像信息
typedef struct {
    uint16_t width;     // 宽
    uint16_t height;    // 高
    PixelFormat format; // 颜色类型
    size_t stride;      // 步长
    void *img;          // 图像指针
} Img_t;
// 校验函数错误码
typedef enum {
    ERR_NO_ERROR = 0,   // 无错误
    ERR_IMG_T = 1,      // Img_t结构体初始化错误
    ERR_IMG_DATA = 2,   // img图像指针错误
    ERR_IMG_FORMAT = 3, // 图像颜色格式错误
    ERR_IMG_SIZE = 4,   // 图像尺寸错误
    ERR_IMG_ROI = 5,    // ROI错误
    ERR_IMG_ALL,        // 总错误数
} util_ErrorCode;

extern char *utilErrorMsg[];
// 错误打印函数指针：util库
typedef void (*util_ErrorOutputFunc)(char *file, int line,
                                     util_ErrorCode errorCode,
                                     const char *info);
// infoBuffer大小
#define INFO_SIZE 128
// 没有info信息
#define NO_INFO NULL
#ifdef __cplusplus
}
#endif
#endif