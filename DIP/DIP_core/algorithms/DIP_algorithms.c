#include "DIP_algorithms.h"
#include "DIP_type.h"
#include "DIP_utils.h"
#include <stdio.h>
#if defined(PLATFORM_GENERIC)
#include "generic_algo.h"
#elif defined(PLATFORM_ARM)
#include "arm_math_algo.h"
#endif

/*****************点运算颜色转换****************/
img_bool gray_to_rgb565(const Img_t *grayImg, uint16_t *rgb565Array) {
    img_bool process;
    // 校验参数
    if (!img_paramsCheck(grayImg, IMG_FMT_GRAY8, img_true)) {
        return img_false;
    }
    if (!rgb565Array) {
        return img_false;
    }
#if defined(PLATFORM_GENERIC)
    process = G_gray_to_rgb565(grayImg, rgb565Array);
#elif defined(PLATFORM_ARM)
    process =
#endif

    return process;
}

img_bool rgb565_to_gray(Img_t *rgbImg, Img_t *grayImg) {
    img_bool process;
    if (!img_paramsCheck(rgbImg, IMG_FMT_RGB565, img_true) ||
        !img_paramsCheck(grayImg, IMG_FMT_GRAY8, img_true) ||
        !img_sizeIsEqualCheck(rgbImg, grayImg)) {
        return img_false;
    }
#if defined(PLATFORM_GENERIC)
    process = G_rgb565_to_gray(rgbImg, grayImg);
#elif defined(PLATFORM_ARM)
    process =
#endif

    return process;
}
img_bool gray_to_bin(Img_t *grayImg, Img_t *binImg, uint8_t threshold,
                     colorInvert isInvert) {
    img_bool process;
    // 校验参数
    if (!img_paramsCheck(grayImg, IMG_FMT_GRAY8, img_true) ||
        !img_paramsCheck(binImg, IMG_FMT_BIN, img_true) ||
        !img_sizeIsEqualCheck(grayImg, binImg)) {
        return img_false;
    }
#if defined(PLATFORM_GENERIC)
    process = G_gray_to_bin(grayImg, binImg, threshold, isInvert);
#elif defined(PLATFORM_ARM)
    process =
#endif

    return process;
}
img_bool rgb565_to_yuv422(Img_t *rgbImg, Img_t *yuvImg) {
    img_bool process;
    // 校验参数
    if (!img_paramsCheck(rgbImg, IMG_FMT_RGB565, img_true) ||
        !img_paramsCheck(yuvImg, IMG_FMT_YUYV, img_true) ||
        !img_sizeIsEqualCheck(rgbImg, yuvImg)) {
        return img_false;
    }
#if defined(PLATFORM_GENERIC)
    process = G_rgb565_to_yuv422(rgbImg, yuvImg);
#elif defined(PLATFORM_ARM)
    process =
#endif

    return process;
}

img_bool yuv422_to_rgb565(Img_t *yuvImg, Img_t *rgbImg) {
    img_bool process;
    // 校验参数
    if (!img_paramsCheck(rgbImg, IMG_FMT_RGB565, img_true) ||
        !img_paramsCheck(yuvImg, IMG_FMT_YUYV, img_true) ||
        !img_sizeIsEqualCheck(rgbImg, yuvImg)) {
        return img_false;
    }
#if defined(PLATFORM_GENERIC)
    process = G_yuv422_to_rgb565(yuvImg, rgbImg);
#elif defined(PLATFORM_ARM)
    process =
#endif

    return process;
}

img_bool yuv422_to_gray(Img_t *yuvImg, Img_t *grayImg) {
    img_bool process;
    // 校验参数
    if (!img_paramsCheck(yuvImg, IMG_FMT_YUYV, img_true) ||
        !img_paramsCheck(grayImg, IMG_FMT_GRAY8, img_true) ||
        !img_sizeIsEqualCheck(yuvImg, grayImg)) {
        return img_false;
    }
#if defined(PLATFORM_GENERIC)
    process = G_yuv422_to_gray(yuvImg, grayImg);
#elif defined(PLATFORM_ARM)
    process =
#endif

    return process;
}

/*****************点运算图像去噪****************/
img_bool addSaltPepperNoise(Img_t *grayImg, double salt_prob,
                            double pepper_prob) {
    img_bool process;
    // 校验参数
    if (!img_paramsCheck(grayImg, IMG_FMT_GRAY8, img_true)) {
        return img_false;
    }
    if ((salt_prob + pepper_prob) > 0.5) {
        printf("salt and pepper too big");
        return img_false;
    }
#if defined(PLATFORM_GENERIC)
    process = G_addSaltPepperNoise(grayImg, salt_prob, pepper_prob);
#elif defined(PLATFORM_ARM)
    process =
#endif
    return process;
}

img_bool medianFilter(Img_t *grayImg) {
    img_bool process;
    // 校验参数
    if (!img_paramsCheck(grayImg, IMG_FMT_GRAY8, img_true)) {
        return img_false;
    }
#if defined(PLATFORM_GENERIC)
    process = G_medianFilter(grayImg);
#elif defined(PLATFORM_ARM)
    process =
#endif
    return process;
}
img_bool medianFilter_Fast(Img_t *grayImg) {
    img_bool process;
    // 校验参数
    if (!img_paramsCheck(grayImg, IMG_FMT_GRAY8, img_true)) {
        return img_false;
    }
#if defined(PLATFORM_GENERIC)
    process = G_medianFilter_Fast(grayImg);
#elif defined(PLATFORM_ARM)
    process =
#endif
    return process;
}