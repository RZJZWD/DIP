#include "DIP_utils.h"
#include "generic_algo.h"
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
            if (gray_lut_initialized == img_false) {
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
                rgb_row[x] = gray_lut[gray_row[x]];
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
img_bool G_rgb565_to_yuv422(Img_t *rgbImg, Img_t *yuvImg) {

    const float COEF_R_Y = 0.299f;
    const float COEF_G_Y = 0.587f;
    const float COEF_B_Y = 0.114f;
    const float COEF_U_R = -0.147f;
    const float COEF_U_G = -0.289f;
    const float COEF_U_B = 0.436f;
    const float COEF_V_R = 0.615f;
    const float COEF_V_G = -0.515f;
    const float COEF_V_B = -0.100f;
    const float Y_OFFSET = 16.0f;
    const float UV_OFFSET = 128.0f;
    const float SCALE = 219.0f / 255.0f; // Y范围压缩系数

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

            // 分解为8位分量
            uint8_t r0 = (rgb0 >> 11) & 0x1F;
            uint8_t g0 = (rgb0 >> 5) & 0x3F;
            uint8_t b0 = rgb0 & 0x1F;

            uint8_t r1 = (rgb1 >> 11) & 0x1F;
            uint8_t g1 = (rgb1 >> 5) & 0x3F;
            uint8_t b1 = rgb1 & 0x1F;

            // 转换为浮点并还原0-255范围
            float r0_f = r0 * (255.0f / 31.0f);
            float g0_f = g0 * (255.0f / 63.0f);
            float b0_f = b0 * (255.0f / 31.0f);

            float r1_f = r1 * (255.0f / 31.0f);
            float g1_f = g1 * (255.0f / 63.0f);
            float b1_f = b1 * (255.0f / 31.0f);

            // 计算YUV分量
            float y0 = r0_f * COEF_R_Y + g0_f * COEF_G_Y + b0_f * COEF_B_Y;
            float u =
                (r0_f * COEF_U_R + g0_f * COEF_U_G + b0_f * COEF_U_B) * SCALE +
                UV_OFFSET;
            float v =
                (r0_f * COEF_V_R + g0_f * COEF_V_G + b0_f * COEF_V_B) * SCALE +
                UV_OFFSET;

            float y1 = r1_f * COEF_R_Y + g1_f * COEF_G_Y + b1_f * COEF_B_Y;

            // 裁剪到有效范围
            y0 = y0 < 0 ? 0 : (y0 > 255 ? 255 : y0);
            u = u < 0 ? 0 : (u > 255 ? 255 : u);
            v = v < 0 ? 0 : (v > 255 ? 255 : v);
            y1 = y1 < 0 ? 0 : (y1 > 255 ? 255 : y1);

            // 转换为8位整数
            yuv[x * 2 + 0] = (uint8_t)y0;
            yuv[x * 2 + 1] = (uint8_t)u;
            yuv[x * 2 + 2] = (uint8_t)y1;
            yuv[x * 2 + 3] = (uint8_t)v;
        }

        // 步长处理（保持原有逻辑）
        rgb += (rgbImg->stride / sizeof(uint16_t));
        yuv += stride;
    }

    return img_true;
}

img_bool G_yuv422_to_rgb565(Img_t *yuvImg, Img_t *rgbImg) {
    if (!img_paramsIsValidate(rgbImg, IMG_FMT_RGB565, img_true) ||
        !img_paramsIsValidate(yuvImg, IMG_FMT_YUYV, img_true) ||
        !img_sizeIsEqual(rgbImg, yuvImg)) {
        return img_false;
    }

    const float COEF_R_V = 1.402f; // BT.601标准系数
    const float COEF_G_U = 0.344f;
    const float COEF_G_V = 0.714f;
    const float COEF_B_U = 1.772f;
    const float Y_OFFSET = 16.0f;
    const float UV_OFFSET = 128.0f;
    const float SCALE = 255.0f / 219.0f; // Y范围还原系数

    uint8_t *yuv = (uint8_t *)yuvImg->img;
    uint16_t *rgb = (uint16_t *)rgbImg->img;
    int width = yuvImg->width;
    int height = yuvImg->height;
    int stride = yuvImg->stride;

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x += 2) {
            // 提取YUV分量（YUYV格式）
            uint8_t Y0 = yuv[x * 2 + 0];
            uint8_t U = yuv[x * 2 + 1];
            uint8_t Y1 = yuv[x * 2 + 2];
            uint8_t V = yuv[x * 2 + 3];

            // 转换为浮点数并还原0-255范围
            float y0 = (Y0 - Y_OFFSET) * SCALE;
            float y1 = (Y1 - Y_OFFSET) * SCALE;
            float u = U - UV_OFFSET;
            float v = V - UV_OFFSET;

            // RGB计算（BT.601标准）
            float r0 = y0 + v * COEF_R_V;
            float g0 = y0 - u * COEF_G_U - v * COEF_G_V;
            float b0 = y0 + u * COEF_B_U;

            float r1 = y1 + v * COEF_R_V;
            float g1 = y1 - u * COEF_G_U - v * COEF_G_V;
            float b1 = y1 + u * COEF_B_U;

            // 裁剪到0-255范围
            r0 = r0 < 0 ? 0 : (r0 > 255 ? 255 : r0);
            g0 = g0 < 0 ? 0 : (g0 > 255 ? 255 : g0);
            b0 = b0 < 0 ? 0 : (b0 > 255 ? 255 : b0);

            r1 = r1 < 0 ? 0 : (r1 > 255 ? 255 : r1);
            g1 = g1 < 0 ? 0 : (g1 > 255 ? 255 : g1);
            b1 = b1 < 0 ? 0 : (b1 > 255 ? 255 : b0);

            // 将浮点数转换为RGB565整型值
            // R分量：0-31（5位），G分量：0-63（6位），B分量：0-31（5位）
            uint16_t r5 = (uint16_t)(r0 * (31.0f / 255.0f) + 0.5f); // 四舍五入
            uint16_t g6 = (uint16_t)(g0 * (63.0f / 255.0f) + 0.5f);
            uint16_t b5 = (uint16_t)(b0 * (31.0f / 255.0f) + 0.5f);

            // 组合成RGB565格式
            rgb[x] = (r5 << 11) | (g6 << 5) | b5;

            r5 = (uint16_t)(r1 * (31.0f / 255.0f) + 0.5f);
            g6 = (uint16_t)(g1 * (63.0f / 255.0f) + 0.5f);
            b5 = (uint16_t)(b1 * (31.0f / 255.0f) + 0.5f);

            rgb[x + 1] = (r5 << 11) | (g6 << 5) | b5;
        }

        // 步长处理（保持原有逻辑）
        yuv += stride;
        rgb += (rgbImg->stride / sizeof(uint16_t));
    }

    return img_true;
}

img_bool G_yuv422_to_gray(Img_t *yuvImg, Img_t *grayImg) {
    // 参数校验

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