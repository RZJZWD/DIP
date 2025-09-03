#ifndef _DIP_ALGO_H_
#define _DIP_ALGO_H_

#ifdef __cplusplus
extern "C" {
#endif

// #include "DIP_def.h"
#include "DIP_type.h"
#include <stdbool.h>

/**
 * 可以使用gray_to_rgb565函数来封装lcd显示灰度图，或者自行封装
 * 这里提供了灰度转rgb的查表函数，如果要使用的话请在初始化中添加
 * 自封装lcd显示灰度，也就是根据灰度图查表得到对应rgb值然后写到显示缓冲区
 */
/**
 * @brief 初始化灰度映射RGB565表
 */
void init_rgb565_to_gray_Lut(void);

/*****************点运算颜色转换****************/

/**
 * @brief 将8位灰度图像转换为RGB565格式的目标数组
 * @param grayImg   输入灰度图像 (GRAY8格式)
 * @param rgb565Array 目标RGB565数组 (需预先分配足够空间)
 * @return 转换成功返回img_true，失败返回img_false
 */
img_bool gray_to_rgb565(const Img_t *grayImg, uint16_t *rgb565Array);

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
 * @return img_bool 处理成功返回img_true
 */
img_bool addSaltPepperNoise(Img_t *grayImg, double salt_prob,
                            double pepper_prob);
/**
 * @brief 中值滤波，3x3矩阵，快速选择算法，边界镜像处理
 * @param grayImg 灰度图
 * @return img_bool 处理成功返回img_true
 */
img_bool medianFilter(Img_t *grayImg);

/**
 * @brief 快速中值滤波，3x3矩阵，排序网络，边界镜像处理
 * @param grayImg 灰度图
 * @return img_bool 处理成功返回img_true
 */
img_bool medianFilter_Fast(Img_t *grayImg);
/*****************形态学运算****************/

#ifdef __cplusplus
}
#endif
#endif