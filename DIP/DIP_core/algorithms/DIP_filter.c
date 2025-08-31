#include "DIP_algorithms.h"
#include "DIP_type.h"
#include "DIP_utils.h"
#include <stdio.h>
#include <stdlib.h>
#if defined(PLATFORM_GENERIC)
#include "generic_algo.h"
#elif defined(PLATFORM_ARM)
#include "arm_math_algo.h"
#endif
/*****************点运算图像去噪****************/
img_bool addSaltPepperNoise(Img_t *grayImg, double salt_prob,
                            double pepper_prob) {
    img_bool process;
    // 校验参数
    if (!img_paramsIsValidate(grayImg, IMG_FMT_GRAY8, img_true)) {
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
    if (!img_paramsIsValidate(grayImg, IMG_FMT_GRAY8, img_true)) {
        return img_false;
    }
#if defined(PLATFORM_GENERIC)
    process = G_medianFilter(grayImg);
#elif defined(PLATFORM_ARM)
    process =
#endif
    return process;
}
img_bool medianFilter_Fast(Img_t *grayImg);