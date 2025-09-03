#ifndef _DIP_UTILS_H_
#define _DIP_UTILS_H_

#ifdef __cplusplus
extern "C" {
#endif

// #include "DIP_def.h"
#include "DIP_type.h"
#include <stdbool.h>

// 检查是否对齐 align必须是2的幂次
#define IS_ALIGNED(ptr, align) (((uintptr_t)(ptr) & ((align) - 1)) == 0)
// 检查是否为2的幂次
#define IS_POWER_OF_TWO(n) ((n & (n - 1)) == 0)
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
/***************底层工具************/
/**
 * @brief 计算目标图像的步长，只用到Img_t的宽度和颜色格式
 * @param img 目标图像
 * @param alignment
 * 对齐字节数，必须必须是2的幂次，一般默认填入ALIGNMENT，在DIP_def.h
 * @return 目标图像的步长
 */
size_t calculateImgStride(Img_t *img, size_t alignment);
/**
 * @brief 带步长的内存设置
 * @param dst   目标图像对象
 * @param value 设置的值
 */
void img_memset(Img_t *dst, int value);

/**
 * @brief 带步长的内存复制
 * @param dst 目标图像
 * @param src 源图像
 * @param value 尺寸不同时的填充值，0黑色，1白色
 */
void img_memcpy(Img_t *dst, const Img_t *src, int value);
/**
 * @brief 释放图片申请的内存空间
 * @param src 原图像
 */
void img_free(Img_t *src);

/**
 * @brief 创建字节对齐图像，图像信息必须与图像文件srcData的信息完全符合
 * 不再使用所创建的图片时请务必调用img_free()
 * @param srcData   图像数组，一般是紧凑图像
 * @param width     图像宽度，严格等于原图宽度
 * @param height    图像高度，严格等于原图宽度
 * @param format    图像颜色格式，目前支持八位灰度GRAY8，十六位真色彩RGB565
 * @param alignment
 * 对齐字节数，必须必须是2的幂次，一般默认填入ALIGNMENT，在DIP_def.h
 * @return
 * 返回字节对齐且填充行的图像
 */
Img_t createAlignedImg(void *srcData, uint16_t width, uint16_t height,
                       PixelFormat format, size_t alignment);
/**
 * @brief
 * 创建空的字节对齐图像，如果用来转换颜色，图像信息必须与原图的信息完全符合
 * 不再使用所创建的图片时请务必调用img_free()
 * @param width     图像宽度，严格等于原图宽度
 * @param height    图像高度，严格等于原图宽度
 * @param format    图像颜色格式，目前支持八位灰度GRAY8，十六位真色彩RGB565
 * @param alignment
 * 对齐字节数，必须必须是2的幂次，一般默认填入ALIGNMENT，在DIP_def.h，不对齐就选1
 * @return
 * 返回字节对齐且填充行的图像img对象
 */
Img_t createEmptyAlignedImg(uint16_t width, uint16_t height, PixelFormat format,
                            size_t alignment);
/**
 * @brief 开ROI窗口，零拷贝方式，不需要调用img_free()
 * @param src 原图
 * @param x ROI区域左上角x坐标
 * @param y ROI区域左上角y坐标
 * @param width ROI区域宽度
 * @param height ROI区域高度
 * @return img_t对象，结构体图像指针指向计算后的ROI起始点
 */
Img_t openRoiWindow(const Img_t *src, uint16_t x, uint16_t y, uint16_t width,
                    uint16_t height);
/**
 * @brief 创建ROI图片并拷贝数据，结束时需要调用img_free()
 * @param src 原图
 * @param x ROI区域左上角x坐标
 * @param y ROI区域左上角y坐标
 * @param width ROI区域宽度
 * @param height ROI区域高度
 * @return img_t对象
 */
Img_t creatRoiImg(const Img_t *src, uint16_t x, uint16_t y, uint16_t width,
                  uint16_t height, size_t alignment);
/**
 * @brief 检查图像参数结构体，颜色，图像指针合法性
 * @param img 图像对象
 * @param PixelFormat 颜色格式，设置为0则是不检查颜色
 * @param isCheckData 是否检查图像数据指针
 * @param alignment 图像对齐字节，建议与原图保持一致
 * @return
 */

/*************错误信息处理************/
/**
 * @brief 返回上一次的错误码
 * @param NULL
 * @return 错误码
 */
util_ErrorCode util_getErrCode(void);
/**
 * @brief 设置错误输出函数
 * @param func 函数
 */
void util_setErrorOutput(util_ErrorOutputFunc func);
/**
 * @brief 默认错误输出函数，printf方式
 * @param error 错误码
 * @param info 自定义附加信息，没有则传入NO_INFO
 */
void util_defaultErrorOutput(char *file, int line, util_ErrorCode errorCode,
                             const char *info);
/**
 * @brief 检查图像参数是否合法，内部会打印错误码
 * @param img img结构体
 * @param PixelFormat 颜色格式，传入img_false不检查颜色格式
 * @param isCheckData 是否检查图像数据指针
 * @return 合法返回img_true，不合法返回img_false
 */
img_bool img_paramsCheck(const Img_t *img, PixelFormat PixelFormat,
                         img_bool isCheckData);
/**
 * @brief 检查图像宽高是否一致
 * @param img1 图一结构体
 * @param img2 图二结构体
 * @return 合法返回img_true，不合法返回img_false
 */
img_bool img_sizeIsEqualCheck(const Img_t *img1, const Img_t *img2);
/**
 * @brief 检查图像颜色格式是否一致
 * @param img1 图一结构体
 * @param img2 图二结构体
 * @return 合法返回img_true，不合法返回img_false
 */
img_bool img_formatIsEqualCheck(const Img_t *img1, const Img_t *img2);

/************创建颜色查表***********/
extern uint16_t rgb565_to_gray_lut[256];
// rgb565_to_gray_lut是否初始化
extern img_bool rgb565_to_gray_lut_initialized;
/**
 * @brief 初始化灰度映射RGB565表
 */
void init_rgb565_to_gray_Lut(void);

/************统计*******************/

/**
 * @brief 计算灰度直方图
 * @param grayImg 灰度图
 * @param his 存储灰度直方图数据的数组
 * @param his_size 灰度直方图大小，sizeof(his)
 * @return img_bool 成功返回img_true
 */
img_bool img_calcGrayHistogram(Img_t *grayImg, uint8_t *his, size_t his_size);

/**
 * @brief 获取window_size大小的窗内指定位置像素，边界使用镜像处理
 * @param img 图像结构体
 * @param center_x 待处理像素的x坐标
 * @param center_y 待处理像素的y坐标
 * @param window_size 窗大小，3x3窗口传入3，5x5窗口传入5
 * @param window 保存窗内像素的数组，大小一定要符合window_size
 * @return img_bool 成功返回img_true
 */
img_bool extract_window(Img_t *img, int center_x, int center_y, int window_size,
                        uint8_t *window);

/***************算法工具*************** */

/**
 * @brief 快速选择第k大的元素，lomuto划分
 * @param arr 数组
 * @param left 左边界
 * @param right 右边界
 * @param k
 * @return uint8_t
 */
uint8_t quickSelectTopK(uint8_t arr[], int left, int right, int k);

/**
 * @brief 3x3排序网络
 * @param arr 传入数组并排序
 */
void sorting_network_9(uint8_t arr[9]);

#ifdef __cplusplus
}
#endif
#endif