#ifndef _DIP_ALGO_H_
#define _DIP_ALGO_H_

#ifdef __cplusplus
extern "C" {
#endif

// #include "DIP_def.h"
#include "DIP_type.h"
#include <stdbool.h>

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
/**
 * @brief rgb565转hsv24格式
 * @param rgbImg rgb565图
 * @param hsvImg hsv图
 * @return img_bool
 */
img_bool rgb565_to_hsv24(Img_t *rgbImg, Img_t *hsvImg);
/**
 * @brief hsv24转gb565格式
 * @param rgbImg rgb565图
 * @param hsvImg hsv图
 * @return img_bool
 */
// img_bool hsv24_to_rgb565(Img_t *rgbImg, Img_t *hsvImg);
/*****************点运算图像平滑****************/

/**
 * @brief 为灰度图添加椒盐噪声
 * @param grayImg  灰度图像
 * @param salt_prob  盐（白色）噪声概率
 * @param pepper_prob  椒（黑色）噪声概率
 * @return img_bool 处理成功返回img_true
 */
img_bool gray_add_salt_pepper_noise(Img_t *grayImg, double salt_prob,
                                    double pepper_prob);
/**
 * @brief 中值滤波，3x3矩阵，快速选择算法，边界镜像处理
 * @param grayImg 灰度图
 * @return img_bool 处理成功返回img_true
 */
img_bool gray_medianFilter(Img_t *grayImg);

/**
 * @brief 快速中值滤波，3x3矩阵，排序网络，边界镜像处理
 * @param grayImg 灰度图
 * @return img_bool 处理成功返回img_true
 */
img_bool gray_medianFilter_SortNet(Img_t *grayImg);

/**
 * @brief 均值滤波
 * @param grayImg 灰度图
 * @return img_bool 处理成功返回img_true
 */
img_bool gray_meanFilter(Img_t *grayImg);
/*****************点运算图像平滑****************/

/*****************点运算灰度变换****************/
/**
 * @brief 灰度线性变换
 * @param grayImg 灰度图像
 * @param targetMax 目标最大灰度值
 * @param targetMin 目标最小灰度值
 * @return img_bool
 */
img_bool gray_transform_linear(Img_t *grayImg, uint8_t targetMax,
                               uint8_t targetMin);
/**
 * @brief 对数变换
 * @param grayImg 灰度图像
 * @param c 缩放常数（通常取 1.0 / log(1 + 255)）输入0则是使用查表计算c=1


 * @return img_bool
 */
img_bool gray_transform_log(Img_t *grayImg, double c);

/**
 * @brief 直方图均衡化变换
 * @param grayImg 灰度图
 * @return img_bool
 */
img_bool gray_transform_equalizeHist(Img_t *grayImg);
/**
 * @brief 直方图均衡化变换，浮点计算
 * @param grayImg 灰度图
 * @return img_bool
 */
img_bool gray_transform_equalizeHist_f(Img_t *grayImg);
/*****************点运算灰度变换****************/

/*****************形态学运算********************/

/**
 * @brief 二值腐蚀
 * @param binImg 二值图像
 * @param structElemSize 只支持矩形结构元素，3x3矩形传入3
 * @return img_bool
 */
img_bool bin_morph_erosion(Img_t *binImg, uint8_t structElemSize);

/**
 * @brief 二值膨胀
 * @param binImg 二值图像
 * @param structElemSize 只支持矩形结构元素，3x3矩形传入3
 * @return img_bool
 */
img_bool bin_morph_dilation(Img_t *binImg, uint8_t structElemSize);

/**
 * @brief 二值开运算，先腐蚀后膨胀，
 * @param binImg 二值图像
 * @param structElemSize 只支持矩形结构元素，3x3矩形传入3
 * @return img_bool
 */
img_bool bin_morph_opening(Img_t *binImg, uint8_t structElemSize);

/**
 * @brief 二值闭运算，先膨胀后腐蚀
 * @param binImg 二值图像
 * @param structElemSize 只支持矩形结构元素，3x3矩形传入3
 * @return img_bool
 */
img_bool bin_morph_closing(Img_t *binImg, uint8_t structElemSize);

/*****************形态学运算********************/

/*****************颜色识别********************/

/**
 * @brief hsv阈值分割，目标像素白，背景像素黑
 * @param hsvImg hsv图像
 * @param binImg 二值图像
 * @param threshold hsv阈值
 * @return img_bool
 */
img_bool hsv_threshold_segment(Img_t *hsvImg, Img_t *binImg,
                               HSV_Threshold *threshold);
/**
 * @brief yuv阈值分割，目标像素白，背景像素黑
 * @param hsvImg hsv图像
 * @param binImg 二值图像
 * @param threshold hsv阈值
 * @return img_bool
 */
img_bool yuv_threshold_segment(Img_t *yuvImg, Img_t *binImg,
                               YUV_Threshold *threshold);
/*****************颜色识别********************/

#ifdef __cplusplus
}
#endif
#endif