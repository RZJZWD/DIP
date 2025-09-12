#include "DIP_algorithms.h"
#include "DIP_type.h"
#include "DIP_utils.h"
#include <stdio.h>
#if defined(PLATFORM_GENERIC)
#include "generic_algo.h"
#elif defined(PLATFORM_ARM)
#include "arm_algo.h"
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
    process = ARM_gray_to_rgb565(grayImg, rgb565Array);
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
    process = ARM_rgb565_to_gray(rgbImg, grayImg);
#endif

    return process;
}
img_bool gray_to_bin(Img_t *grayImg, Img_t *binImg, uint8_t threshold,
                     colorInvert isInvert) {
    img_bool process;
    // 校验参数
    if (!img_paramsCheck(grayImg, IMG_FMT_GRAY8, img_true) ||
        !img_paramsCheck(binImg, IMG_FMT_BIN8, img_true) ||
        !img_sizeIsEqualCheck(grayImg, binImg)) {
        return img_false;
    }
#if defined(PLATFORM_GENERIC)
    process = G_gray_to_bin(grayImg, binImg, threshold, isInvert);
#elif defined(PLATFORM_ARM)
    process = ARM_gray_to_bin(grayImg, binImg, threshold, isInvert);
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
    process = ARM_rgb565_to_yuv422(rgbImg, yuvImg);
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
    process = ARM_yuv422_to_rgb565(yuvImg, rgbImg);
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
    process = ARM_yuv422_to_gray(yuvImg, grayImg);
#endif

    return process;
}

img_bool rgb565_to_hsv24(Img_t *rgbImg, Img_t *hsvImg) {
    img_bool process;
    // 校验参数
    if (!img_paramsCheck(rgbImg, IMG_FMT_RGB565, img_true) ||
        !img_paramsCheck(hsvImg, IMG_FMT_HSV24, img_true) ||
        !img_sizeIsEqualCheck(rgbImg, hsvImg)) {
        return img_false;
    }
#if defined(PLATFORM_GENERIC)
    process = G_rgb565_to_hsv24(rgbImg, hsvImg);
#elif defined(PLATFORM_ARM)
    process = ARM_rgb565_to_hsv24(rgbImg, hsvImg);
#endif

    return process;
}

// img_bool hsv24_to_rgb565(Img_t *rgbImg, Img_t *hsvImg) {
//     img_bool process;
//     // 校验参数
//     if (!img_paramsCheck(rgbImg, IMG_FMT_RGB565, img_true) ||
//         !img_paramsCheck(hsvImg, IMG_FMT_HSV24, img_true) ||
//         !img_sizeIsEqualCheck(rgbImg, hsvImg)) {
//         return img_false;
//     }
// #if defined(PLATFORM_GENERIC)
//     process = G_hsv24_to_rgb565(rgbImg, hsvImg);
// #elif defined(PLATFORM_ARM)
//     process =
// #endif

//     return process;
// }
/*****************点运算图像平滑****************/
img_bool gray_add_salt_pepper_noise(Img_t *grayImg, double salt_prob,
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
    process = G_gray_add_salt_pepper_noise(grayImg, salt_prob, pepper_prob);
#elif defined(PLATFORM_ARM)
    process = ARM_gray_add_salt_pepper_noise(grayImg, salt_prob, pepper_prob);
#endif
    return process;
}

img_bool gray_medianFilter(Img_t *grayImg) {
    img_bool process;
    // 校验参数
    if (!img_paramsCheck(grayImg, IMG_FMT_GRAY8, img_true)) {
        return img_false;
    }
#if defined(PLATFORM_GENERIC)
    process = G_gray_medianFilter(grayImg);
#elif defined(PLATFORM_ARM)
    process = ARM_gray_medianFilter(grayImg);
#endif
    return process;
}
img_bool gray_medianFilter_SortNet(Img_t *grayImg) {
    img_bool process;
    // 校验参数
    if (!img_paramsCheck(grayImg, IMG_FMT_GRAY8, img_true)) {
        return img_false;
    }
#if defined(PLATFORM_GENERIC)
    process = G_gray_medianFilter_SortNet(grayImg);
#elif defined(PLATFORM_ARM)
    process = ARM_gray_medianFilter_SortNet(grayImg);
#endif
    return process;
}
img_bool gray_meanFilter(Img_t *grayImg) {
    img_bool process;
    // 校验参数
    if (!img_paramsCheck(grayImg, IMG_FMT_GRAY8, img_true)) {
        return img_false;
    }
#if defined(PLATFORM_GENERIC)
    process = G_gray_meanFilter(grayImg);
#elif defined(PLATFORM_ARM)
    process = ARM_gray_meanFilter(grayImg);
#endif
    return process;
}

/*****************点运算灰度变换****************/
img_bool gray_transform_linear(Img_t *grayImg, uint8_t targetMax,
                               uint8_t targetMin) {
    img_bool process;
    // 校验参数
    if (!img_paramsCheck(grayImg, IMG_FMT_GRAY8, img_true)) {
        return img_false;
    }
#if defined(PLATFORM_GENERIC)
    process = G_gray_transform_linear(grayImg, targetMax, targetMin);
#elif defined(PLATFORM_ARM)
    process = ARM_gray_transform_linear(grayImg, targetMax, targetMin);
#endif
    return process;
}
img_bool gray_transform_log(Img_t *grayImg, double c) {
    img_bool process;
    // 校验参数
    if (!img_paramsCheck(grayImg, IMG_FMT_GRAY8, img_true)) {
        return img_false;
    }
#if defined(PLATFORM_GENERIC)
    process = G_gray_transform_log(grayImg, c);
#elif defined(PLATFORM_ARM)
    process = ARM_gray_transform_log(grayImg, c);
#endif
    return process;
}
img_bool gray_transform_equalizeHist(Img_t *grayImg) {
    img_bool process;
    // 校验参数
    if (!img_paramsCheck(grayImg, IMG_FMT_GRAY8, img_true)) {
        return img_false;
    }
#if defined(PLATFORM_GENERIC)
    process = G_gray_transform_equalizeHist(grayImg);
#elif defined(PLATFORM_ARM)
    process = ARM_gray_transform_equalizeHist(grayImg);
#endif
    return process;
}
img_bool gray_transform_equalizeHist_f(Img_t *grayImg) {
    img_bool process;
    // 校验参数
    if (!img_paramsCheck(grayImg, IMG_FMT_GRAY8, img_true)) {
        return img_false;
    }
#if defined(PLATFORM_GENERIC)
    process = G_gray_transform_equalizeHist_f(grayImg);
#elif defined(PLATFORM_ARM)
    process = ARM_gray_transform_equalizeHist_f(grayImg);
#endif
    return process;
}
/*****************点运算灰度变换****************/

/*****************形态学运算********************/

img_bool bin_morph_erosion(Img_t *binImg, uint8_t structElemSize) {
    img_bool process;
    // 校验参数
    if (!img_paramsCheck(binImg, IMG_FMT_BIN8, img_true)) {
        return img_false;
    }
#if defined(PLATFORM_GENERIC)
    process = G_bin_morph_erosion(binImg, structElemSize);
#elif defined(PLATFORM_ARM)
    process = ARM_bin_morph_erosion(binImg, structElemSize);
#endif
    return process;
}

img_bool bin_morph_dilation(Img_t *binImg, uint8_t structElemSize) {
    img_bool process;
    // 校验参数
    if (!img_paramsCheck(binImg, IMG_FMT_BIN8, img_true)) {
        return img_false;
    }
#if defined(PLATFORM_GENERIC)
    process = G_bin_morph_dilation(binImg, structElemSize);
#elif defined(PLATFORM_ARM)
    process = ARM_bin_morph_dilation(binImg, structElemSize);
#endif
    return process;
}

img_bool bin_morph_opening(Img_t *binImg, uint8_t structElemSize) {
    img_bool process;
    process = bin_morph_erosion(binImg, structElemSize);
    if (process == img_false)
        return process;
    process = bin_morph_dilation(binImg, structElemSize);
    return process;
}

img_bool bin_morph_closing(Img_t *binImg, uint8_t structElemSize) {
    img_bool process;
    process = bin_morph_dilation(binImg, structElemSize);
    if (process == img_false)
        return process;
    process = bin_morph_erosion(binImg, structElemSize);
    return process;
}
/*****************形态学运算********************/

/*****************颜色识别********************/

img_bool hsv_threshold_segment(Img_t *hsvImg, Img_t *binImg,
                               HSV_Threshold *threshold) {
    img_bool process;
    // 校验参数
    if (!img_paramsCheck(hsvImg, IMG_FMT_HSV24, img_true) ||
        !img_paramsCheck(binImg, IMG_FMT_BIN8, img_true) ||
        !img_sizeIsEqualCheck(hsvImg, binImg)) {
        return img_false;
    }
#if defined(PLATFORM_GENERIC)
    process = G_hsv_threshold_segment(hsvImg, binImg, threshold);
#elif defined(PLATFORM_ARM)
    process = ARM_hsv_threshold_segment(hsvImg, binImg, threshold);
#endif
    return process;
}
img_bool yuv_threshold_segment(Img_t *yuvImg, Img_t *binImg,
                               YUV_Threshold *threshold) {
    img_bool process;
    // 校验参数
    if (!img_paramsCheck(yuvImg, IMG_FMT_YUYV, img_true) ||
        !img_paramsCheck(binImg, IMG_FMT_BIN8, img_true) ||
        !img_sizeIsEqualCheck(yuvImg, binImg)) {
        return img_false;
    }
#if defined(PLATFORM_GENERIC)
    process = G_yuv_threshold_segment(yuvImg, binImg, threshold);
#elif defined(PLATFORM_ARM)
    process = ARM_yuv_threshold_segment(yuvImg, binImg, threshold);
#endif
    return process;
}
/*****************颜色识别********************/