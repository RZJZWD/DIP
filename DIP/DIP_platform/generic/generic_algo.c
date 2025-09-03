#include "generic_algo.h"
#include "DIP_utils.h"
#include <string.h>
/*****************点运算颜色转换****************/
img_bool G_gray_to_rgb565(const Img_t *grayImg, uint16_t *rgb565Array) {
    // 参数有效性检查
    // if (!grayImg || !grayImg->img || grayImg->format != IMG_FMT_GRAY8 ||
    //     !rgb565Array) {
    //     return img_false;
    // }
    const uint16_t width = grayImg->width;
    const uint16_t height = grayImg->height;
    const size_t stride = grayImg->stride;

    // 按行处理图像
    for (uint16_t y = 0; y < height; y++) {
        // 获取当前行指针
        const uint8_t *gray_row = (uint8_t *)grayImg->img + y * stride;
        uint16_t *rgb_row = rgb565Array + y * width;

        // 处理当前行
        for (uint16_t x = 0; x < width; x++) {
            if (rgb565_to_gray_lut_initialized == img_false) {
                uint8_t gray = gray_row[x];

                const float R_COEF = 31.0f / 255.0f;
                const float G_COEF = 63.0f / 255.0f;
                const float B_COEF = 31.0f / 255.0f;

                float r = gray * R_COEF;
                float g = gray * G_COEF;
                float b = gray * B_COEF;

                // 保持原有的截断操作
                r = r > 31.0f ? 31.0f : r;
                g = g > 63.0f ? 63.0f : g;
                b = b > 31.0f ? 31.0f : b;

                rgb_row[x] =
                    (uint16_t)((uint16_t)(r * 255) << 11 |
                               (uint16_t)(g * 255) << 5 | (uint16_t)(b * 255));
            } else {
                rgb_row[x] = rgb565_to_gray_lut[gray_row[x]];
            }
        }
    }

    return img_true;
}

img_bool G_rgb565_to_gray(Img_t *rgbImg, Img_t *grayImg) {
    // 验证参数有效性
    // if (!rgbImg || !grayImg || !rgbImg->img || !grayImg->img ||
    //     rgbImg->format != IMG_FMT_RGB565 || grayImg->format != IMG_FMT_GRAY8
    //     || rgbImg->width != grayImg->width || rgbImg->height !=
    //     grayImg->height) return img_false;

    uint16_t *rgb = (uint16_t *)rgbImg->img;
    uint8_t *gray = (uint8_t *)grayImg->img;

    for (int y = 0; y < rgbImg->height; y++) {
        for (int x = 0; x < rgbImg->width; x++) {
            // 提取RGB565分量 (优化位操作)
            uint16_t pixel = rgb[x];
            uint8_t r = (pixel >> 11) & 0x1F;
            uint8_t g = (pixel >> 5) & 0x3F;
            uint8_t b = pixel & 0x1F;
            // 扩展到8位范围
            r = (r << 3) | (r >> 2); // 5->8位: 255/31≈8.22 -> 左移3位+补低位
            g = (g << 2) | (g >> 4); // 6->8位: 255/63≈4.05 -> 左移2位+补低位
            b = (b << 3) | (b >> 2); // 5->8位: 同
            // 灰度公式: Y = 0.299R + 0.587G + 0.114B
            gray[x] = (uint8_t)(0.299f * r + 0.587f * g + 0.114f * b);
        }
        rgb += (rgbImg->stride / rgbImg->format); // 按步长跳转
        gray += grayImg->stride;
    }
    return img_true;
}
img_bool G_gray_to_bin(Img_t *grayImg, Img_t *binImg, uint8_t threshold,
                       colorInvert isInvert) {
    // if (!grayImg || !binImg || !grayImg->img || !binImg->img ||
    //     grayImg->format != IMG_FMT_GRAY8 || binImg->format != IMG_FMT_BIN ||
    //     grayImg->width != binImg->width || grayImg->height != binImg->height)
    //     return img_false;

    // 大于阈值的前景颜色,小于阈值的背景颜色
    uint8_t fg_value, bg_value;
    if (isInvert == IMG_INVERT) {
        fg_value = BLACK_BIN;
        bg_value = WHITE_BIN;
    } else {
        fg_value = WHITE_BIN;
        bg_value = BLACK_BIN;
    }
    uint8_t *gray = (uint8_t *)grayImg->img;
    uint8_t *bin = (uint8_t *)binImg->img;
    for (int y = 0; y < grayImg->height; y++) {
        for (int x = 0; x < grayImg->width; x++) {
            // 根据阈值二值化：超过阈值为前景，否则为背景
            bin[x] = (gray[x] >= threshold) ? fg_value : bg_value;
        }
        // 按步长跳转
        bin += binImg->stride;
        gray += grayImg->stride;
    }
    return img_true;
}
// 宏定义（RGB到YUV方向，首次出现时注释说明）
#define RGB_TO_YUV_R_Y_COEFF 0.299f  // R分量对Y的贡献系数（Y = 0.299R + ...）
#define RGB_TO_YUV_G_Y_COEFF 0.587f  // G分量对Y的贡献系数
#define RGB_TO_YUV_B_Y_COEFF 0.114f  // B分量对Y的贡献系数
#define RGB_TO_YUV_U_R_COEFF -0.147f // U分量对R的贡献系数（U = -0.147R + ...）
#define RGB_TO_YUV_U_G_COEFF -0.289f // U分量对G的贡献系数
#define RGB_TO_YUV_U_B_COEFF 0.436f  // U分量对B的贡献系数
#define RGB_TO_YUV_V_R_COEFF 0.615f  // V分量对R的贡献系数（V = 0.615R + ...）
#define RGB_TO_YUV_V_G_COEFF -0.515f // V分量对G的贡献系数
#define RGB_TO_YUV_V_B_COEFF -0.100f // V分量对B的贡献系数
#define RGB_Y_OFFSET 16.0f           // Y分量偏移量（Y = Y + 16）
#define RGB_UV_OFFSET 128.0f         // U/V分量偏移量（U/V = U/V + 128）
#define RGB_SCALE (219.0f / 255.0f)  // Y范围压缩系数（Y = Y * 219/255）

img_bool G_rgb565_to_yuv422(Img_t *rgbImg, Img_t *yuvImg) {
    // 参数校验（省略，保持与原代码一致）

    uint16_t *rgb = (uint16_t *)rgbImg->img;
    uint8_t *yuv = (uint8_t *)yuvImg->img;
    int width = rgbImg->width;
    int height = rgbImg->height;
    int stride = yuvImg->stride;

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x += 2) {
            // 提取RGB565分量（两个像素）
            uint16_t rgb0 = rgb[x];
            uint16_t rgb1 = rgb[x + 1];

            // 分解为8位分量（R0/G0/B0和R1/G1/B1）
            uint8_t r0 = (rgb0 >> 11) & 0x1F; // R分量（高位5位）
            uint8_t g0 = (rgb0 >> 5) & 0x3F;  // G分量（中间6位）
            uint8_t b0 = rgb0 & 0x1F;         // B分量（低位5位）
            uint8_t r1 = (rgb1 >> 11) & 0x1F;
            uint8_t g1 = (rgb1 >> 5) & 0x3F;
            uint8_t b1 = rgb1 & 0x1F;

            // 转换为浮点并还原0-255范围（YUV范围：Y∈[0,255], U/V∈[0,255]）
            float r0_f = r0 * (255.0f / 31.0f); // R分量范围扩展（5位→8位）
            float g0_f = g0 * (255.0f / 63.0f); // G分量范围扩展（6位→8位）
            float b0_f = b0 * (255.0f / 31.0f);
            float r1_f = r1 * (255.0f / 31.0f);
            float g1_f = g1 * (255.0f / 63.0f);
            float b1_f = b1 * (255.0f / 31.0f);

            // 计算YUV分量（BT.601标准）
            float y0 =
                r0_f * RGB_TO_YUV_R_Y_COEFF + // Y = 0.299R + 0.587G + 0.114B
                g0_f * RGB_TO_YUV_G_Y_COEFF + b0_f * RGB_TO_YUV_B_Y_COEFF;
            float u =
                (r0_f *
                     RGB_TO_YUV_U_R_COEFF + // U = -0.147R -0.289G +0.436B +128
                 g0_f * RGB_TO_YUV_U_G_COEFF +
                 b0_f * RGB_TO_YUV_U_B_COEFF) *
                    RGB_SCALE +
                RGB_UV_OFFSET;
            float v =
                (r0_f *
                     RGB_TO_YUV_V_R_COEFF + // V = 0.615R -0.515G -0.100B +128
                 g0_f * RGB_TO_YUV_V_G_COEFF +
                 b0_f * RGB_TO_YUV_V_B_COEFF) *
                    RGB_SCALE +
                RGB_UV_OFFSET;

            float y1 = r1_f * RGB_TO_YUV_R_Y_COEFF +
                       g1_f * RGB_TO_YUV_G_Y_COEFF +
                       b1_f * RGB_TO_YUV_B_Y_COEFF;

            // 裁剪到有效范围（0-255）
            y0 = y0 < 0 ? 0 : (y0 > 255 ? 255 : y0);
            u = u < 0 ? 0 : (u > 255 ? 255 : u);
            v = v < 0 ? 0 : (v > 255 ? 255 : v);
            y1 = y1 < 0 ? 0 : (y1 > 255 ? 255 : y1);

            // 转换为8位整数并存储
            yuv[x * 2 + 0] = (uint8_t)y0; // Y0
            yuv[x * 2 + 1] = (uint8_t)u;  // U（共享）
            yuv[x * 2 + 2] = (uint8_t)y1; // Y1
            yuv[x * 2 + 3] = (uint8_t)v;  // V（共享）
        }
        // 步长处理（保持原有逻辑）
        rgb += (rgbImg->stride / sizeof(uint16_t));
        yuv += stride;
    }
    return img_true;
}

// 宏定义（YUV到RGB方向，首次出现时注释说明）
#define YUV_TO_RGB_R_V_COEFF 1.402f // R分量中V的系数（R = Y + 1.402V）
#define YUV_TO_RGB_G_U_COEFF 0.344f // G分量中U的系数（G = Y -0.344U -0.714V）
#define YUV_TO_RGB_G_V_COEFF 0.714f
#define YUV_TO_RGB_B_U_COEFF 1.772f // B分量中U的系数（B = Y + 1.772U）
#define YUV_Y_OFFSET 16.0f          // Y分量偏移量（Y = Y -16）
#define YUV_UV_OFFSET 128.0f        // U/V分量偏移量（U/V = U/V -128）
#define YUV_SCALE (255.0f / 219.0f) // Y范围还原系数（Y = Y * 255/219）

img_bool G_yuv422_to_rgb565(Img_t *yuvImg, Img_t *rgbImg) {
    // 参数校验（省略，保持与原代码一致）

    uint8_t *yuv = (uint8_t *)yuvImg->img;
    uint16_t *rgb = (uint16_t *)rgbImg->img;
    int width = yuvImg->width;
    int height = yuvImg->height;
    int stride = yuvImg->stride;

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x += 2) {
            // 提取YUV422分量（Y0/U/Y1/V）
            uint8_t Y0 = yuv[x * 2 + 0] - YUV_Y_OFFSET; // 去偏移
            uint8_t U = yuv[x * 2 + 1] - YUV_UV_OFFSET;
            uint8_t Y1 = yuv[x * 2 + 2] - YUV_Y_OFFSET;
            uint8_t V = yuv[x * 2 + 3] - YUV_UV_OFFSET;

            // 计算RGB分量（浮点运算）
            float r0 = Y0 + V * YUV_TO_RGB_R_V_COEFF;
            float g0 = Y0 - U * YUV_TO_RGB_G_U_COEFF - V * YUV_TO_RGB_G_V_COEFF;
            float b0 = Y0 + U * YUV_TO_RGB_B_U_COEFF;

            float r1 = Y1 + V * YUV_TO_RGB_R_V_COEFF;
            float g1 = Y1 - U * YUV_TO_RGB_G_U_COEFF - V * YUV_TO_RGB_G_V_COEFF;
            float b1 = Y1 + U * YUV_TO_RGB_B_U_COEFF;

            // 裁剪到有效范围（0-255）
            r0 = r0 < 0 ? 0 : (r0 > 255 ? 255 : r0);
            g0 = g0 < 0 ? 0 : (g0 > 255 ? 255 : g0);
            b0 = b0 < 0 ? 0 : (b0 > 255 ? 255 : b0);
            r1 = r1 < 0 ? 0 : (r1 > 255 ? 255 : r1);
            g1 = g1 < 0 ? 0 : (g1 > 255 ? 255 : g1);
            b1 = b1 < 0 ? 0 : (b1 > 255 ? 255 : b1);

            // 转换为RGB565格式（5位R、6位G、5位B）
            uint16_t r5 = (uint16_t)(r0 * (31.0f / 255.0f) + 0.5f); // 四舍五入
            uint16_t g6 = (uint16_t)(g0 * (63.0f / 255.0f) + 0.5f);
            uint16_t b5 = (uint16_t)(b0 * (31.0f / 255.0f) + 0.5f);

            // 写入RGB565数据（高位在前）
            rgb[x] = (r5 << 11) | (g6 << 5) | b5;     // 像素1
            rgb[x + 1] = (r5 << 11) | (g6 << 5) | b5; // 像素2（共享UV）
        }
        // 步长处理（保持原有逻辑）
        yuv += stride;
        rgb += (rgbImg->stride / sizeof(uint16_t));
    }
    return img_true;
}

img_bool G_yuv422_to_gray(Img_t *yuvImg, Img_t *grayImg) {
    uint8_t *yuv = (uint8_t *)yuvImg->img;
    uint8_t *gray = (uint8_t *)grayImg->img;

    for (int y = 0; y < yuvImg->height; y++) {
        for (int x = 0; x < yuvImg->width; x += 2) {
            gray[x] = (yuv[x * 2 + 0]);
            gray[x + 1] = (yuv[x * 2 + 2]);
        }
        yuv += yuvImg->stride;
        gray += grayImg->stride;
    }
    return img_true;
}

/*****************点运算图像去噪****************/

img_bool G_addSaltPepperNoise(Img_t *grayImg, double salt_prob,
                              double pepper_prob) {

    uint8_t *gray = (uint8_t *)grayImg->img;
    for (uint16_t y = 0; y < grayImg->height; y++) {
        for (uint16_t x = 0; x < grayImg->width; x++) {
            double randVal = (double)rand() / RAND_MAX; // 生成0~1的随机值
            if (randVal < salt_prob) {
                gray[x] = WHITE_BIN; // 盐噪声
            } else if (randVal < (salt_prob + pepper_prob)) {
                gray[x] = BLACK_BIN; // 椒噪声
            }
            // 保持不变
            // gray += y * grayImg->stride;
        }
        gray += grayImg->stride;
    }
    return img_true;
}

img_bool G_medianFilter(Img_t *grayImg) {
    // 参数有效性检查
    if (!grayImg || !grayImg->img || grayImg->format != IMG_FMT_GRAY8) {
        return img_false;
    }

    const uint16_t width = grayImg->width;
    const uint16_t height = grayImg->height;
    const size_t stride = grayImg->stride;
    uint8_t *src = (uint8_t *)grayImg->img;
    uint8_t *dst = (uint8_t *)malloc(width * height * sizeof(uint8_t));
    if (!dst) {
        return img_false;
    }

    // 定义窗口大小（3x3）
    const int windowSize = 3;
    const int halfWindow = windowSize / 2;

    for (uint16_t y = 0; y < height; y++) {
        for (uint16_t x = 0; x < width; x++) {
            // 收集窗口内的像素值
            uint8_t window[windowSize * windowSize];

            extract_window(grayImg, x, y, windowSize, window);

            // 使用快速选择算法找到中值
            // 注意：对于3x3窗口，中值是第5大的元素（索引为4）
            dst[y * width + x] =
                quickSelectTopK(window, 0, (windowSize * windowSize) - 1,
                                ((windowSize * windowSize) + 1) / 2);
        }
    }

    // 将结果复制回原图像
    memcpy(src, dst, width * height * sizeof(uint8_t));
    free(dst);
    return img_true;
}

img_bool G_medianFilter_Fast(Img_t *grayImg) { // 参数有效性检查
    if (!grayImg || !grayImg->img || grayImg->format != IMG_FMT_GRAY8) {
        return img_false;
    }

    const uint16_t width = grayImg->width;
    const uint16_t height = grayImg->height;
    const size_t stride = grayImg->stride;
    uint8_t *src = (uint8_t *)grayImg->img;
    uint8_t *dst = (uint8_t *)malloc(width * height * sizeof(uint8_t));
    if (!dst) {
        return img_false;
    }

    // 定义窗口大小（3x3）
    const int windowSize = 3;
    const int halfWindow = windowSize / 2;

    for (uint16_t y = 0; y < height; y++) {
        for (uint16_t x = 0; x < width; x++) {
            // 收集窗口内的像素值
            uint8_t window[windowSize * windowSize];
            extract_window(grayImg, x, y, windowSize, window);

            // 使用快速选择算法找到中值
            // 注意：对于3x3窗口，中值是第5大的元素（索引为4）
            sorting_network_9(window);
            dst[y * width + x] = window[4];
        }
    }

    // 将结果复制回原图像
    memcpy(src, dst, width * height * sizeof(uint8_t));
    free(dst);
    return img_true;
}