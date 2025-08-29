#ifndef _DIP_UTIL_H_
#define _DIP_UTIL_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "DIP_def.h"
#include <stdbool.h>

// 检查是否对齐 align必须是2的幂次
#define IS_ALIGNED(ptr, align) (((uintptr_t)(ptr) & ((align) - 1)) == 0)
// 检查是否为2的幂次
#define IS_POWER_OF_TWO(n) ((n & (n - 1)) == 0)
// -------------------- 预计算浮点系数的整数近似（256倍） --------------------
// BT.601 标准系数（浮点 → 整数近似：系数 * 256）
#define COEF_V_R 359 // 1.402 * 256 ≈ 359（R = Y + 1.402*(V-128)）
#define COEF_U_G 88  // 0.344 * 256 ≈ 88  （G = Y - 0.344*(U-128)）
#define COEF_V_G 184 // 0.714 * 256 ≈ 184 （G = Y - 0.714*(V-128)）
#define COEF_U_B 454 // 1.772 * 256 ≈ 454 （B = Y + 1.772*(U-128)）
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
                  uint16_t height);
/**
 * @brief 检查图像参数结构体，颜色，图像指针合法性
 * @param img 图像对象
 * @param PixelFormat 颜色格式，设置为0则是不检查颜色
 * @param isCheckData 是否检查图像数据指针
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
void img_setErrorOutput(util_ErrorOutputFunc func);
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
img_bool img_paramsIsValidate(const Img_t *img, PixelFormat PixelFormat,
                              img_bool isCheckData);
/**
 * @brief 检查图像宽高是否一致
 * @param img1 图一结构体
 * @param img2 图二结构体
 * @return
 */
img_bool img_sizeIsEqual(const Img_t *img1, const Img_t *img2);
/**
 * @brief 检查图像颜色格式是否一致
 * @param img1 图一结构体
 * @param img2 图二结构体
 * @return
 */
img_bool img_formatIsEqual(const Img_t *img1, const Img_t *img2);

/***************************灰度转RGB*************************************/
/**
 * 可以使用gray_to_rgb565函数来封装lcd显示灰度图，或者自行封装
 * 这里提供了灰度转rgb的查表函数，如果要使用的话请在初始化中添加
 * 自封装lcd显示灰度，也就是根据灰度图查表得到对应rgb值然后写到显示缓冲区
 */
/**
 * @brief 初始化灰度映射RGB565表
 */
void init_gray_lut(void);
/**
 * @brief 将8位灰度图像转换为RGB565格式的目标数组
 * @param grayImg   输入灰度图像 (GRAY8格式)
 * @param rgb565Array 目标RGB565数组 (需预先分配足够空间)
 * @return 转换成功返回img_true，失败返回img_false
 */
img_bool gray_to_rgb565(const Img_t *grayImg, uint16_t *rgb565Array);

/*****************点运算颜色转换****************/
/**
 * @brief RGB565转灰度，图像宽高需一致
 * @param rgbImg    rgb565图像
 * @param grayImg   灰度图像
 * @return 转换成功返回img_true，失败返回 img_false
 */
img_bool rgb565_to_gray(Img_t *rgbImg, Img_t *grayImg);
/**
 * @brief 灰度转二值图像，二值图像8bit/pixel
 * @param grayImg 灰度图像
 * @param binImg 二值图像
 * @param threshold 阈值
 * @param isInvert 是否反转颜色，IMG_NOINVERT不翻转, IMG_INVERT反转
 * @return 转换成功返回img_true，失败返回 img_false
 */
img_bool gray_to_bin(Img_t *grayImg, Img_t *binImg, uint8_t threshold,
                     colorInvert isInvert);
/**
 * @brief rgb565转yuv422格式，yuv422——YUYV
 * @param rgbImg rgb图
 * @param yuvImg yuv422图
 * @return img_bool 转换成功返回img_true，否则返回img_false
 */
img_bool rgb565_to_yuv422(Img_t *rgbImg, Img_t *yuvImg);
/**
 * @brief yuv转rgb565，内部采用位移操作所以精度有一点的损失
 * @param yuvImg  yuv422图
 * @param rgbImg  rgb图
 * @return img_bool 转换成功返回img_true，失败返回 img_false
 */
img_bool yuv422_to_rgb565(Img_t *yuvImg, Img_t *rgbImg);
/**
 * @brief yuv422转灰度，通过提取Y分量实现
 * @param yuvImg  yuv422图
 * @param grayImg  灰度图
 * @return img_bool 转换成功返回img_true，失败返回 img_false
 */
img_bool yuv422_to_gray(Img_t *yuvImg, Img_t *grayImg);
/*****************点运算图像去噪****************/

/**
 * @brief 为灰度图添加椒盐噪声
 * @param grayImg  灰度图像
 * @param salt_prob  盐（白色）噪声概率
 * @param pepper_prob  椒（黑色）噪声概率
 * @return img_bool 处理成功返回
 */
img_bool addSaltPepperNoise(Img_t *grayImg, double salt_prob,
                            double pepper_prob);

img_bool medianFilter(Img_t *grayImg);
img_bool medianFilter_Fast(Img_t *grayImg);
/*****************形态学运算****************/

#ifdef __cplusplus
}
#endif
#endif