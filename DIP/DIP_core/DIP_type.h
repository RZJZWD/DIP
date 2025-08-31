#ifndef _DIP_TYPE_H_
#define _DIP_TYPE_H_
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// 设置为一般平台
#define PLATFORM_GENERIC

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

// 平台检测
#if defined(PLATFORM_ARM)
// arm平台fpu检测
#if ((defined(__FPU_PRESENT) && (__FPU_PRESENT == 1U)) &&                      \
     (defined(__FPU_USED) && (__FPU_USED == 1U)))
#define SIMD_ALIGNMENT 16
// #define HW_HAS_FPU
#else
#define SIMD_ALIGNMENT 4
// #define HW_NO_FPU
#endif
#elif defined(PLATFORM_GENERIC)
#define SIMD_ALIGNMENT 16
// #define HW_HAS_FPU
#else
#error "unknown platform"
#endif

// 内存分配策略选择
#define DIP_MEMORY_ALLOCATOR_AUTO_DETECT
// #define DIP_MEMORY_ALLOCATOR_CUSTOM

// 根据策略选择内存分配函数
#if defined(DIP_MEMORY_ALLOCATOR_AUTO_DETECT)
#if defined(__MINGW64__) || defined(__MINGW32__)
#include <malloc.h>
#define DIP_align_malloc(size, alignment) _aligned_malloc(size, alignment)
#define DIP_align_free(ptr) _aligned_free(ptr)
#elif defined(__GNUC__) && defined(PLATFORM_ARM)
#include <stdlib.h>
#define DIP_align_malloc(size, alignment) aligned_alloc(alignment, size)
#define DIP_align_free(ptr) free(ptr)
#else
#error "Auto-detection failed for memory allocator"
#endif
#elif defined(DIP_MEMORY_ALLOCATOR_CUSTOM)
// 用户需自行实现以下接口：
#include <stddef.h>
void *custom_aligned_malloc(size_t size, size_t alignment);
void custom_aligned_free(void *ptr);
#define DIP_align_malloc custom_aligned_malloc
#define DIP_align_free custom_aligned_free
#else
#error "Invalid memory allocator selection"
#endif

// 增强阅读性的对齐参数
#define ALIGNMENT (SIMD_ALIGNMENT)
#endif //_DIP_TYPE_H_