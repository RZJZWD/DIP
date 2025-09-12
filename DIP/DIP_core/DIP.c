#include "DIP.h"
#include "DIP_utils.h"
#include "string.h"
// #define RED 0xF800 // 红色
img_bool DIP_Init(void) {
    init_rgb565_to_gray_Lut();
    init_log_lut();
    return img_true;
}

// uint8_t test[256];

// img_bool DIP_process(void) {
//     memset(test, RED, sizeof(test));
//     Img_t testImg = createAlignedImg(test, 16, 16, IMG_FMT_RGB565,
//     ALIGNMENT); Img_t grayImg = createEmptyAlignedImg(testImg.width,
//     testImg.height,
//                                           IMG_FMT_GRAY8, ALIGNMENT);
// }
