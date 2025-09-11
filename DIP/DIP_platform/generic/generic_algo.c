#include "generic_algo.h"
#include "DIP_utils.h"
#include <math.h>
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
            if (is_gray_to_rgb565_lut_initialized() == img_false) {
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
                rgb_row[x] = gray_to_rgb565_lut[gray_row[x]];
            }
        }
    }

    return img_true;
}

img_bool G_rgb565_to_gray(Img_t *rgbImg, Img_t *grayImg) {
    // 验证参数有效性
    // if (!rgbImg || !grayImg || !rgbImg->img || !grayImg->img ||
    //     rgbImg->format != IMG_FMT_RGB565 || grayImg->format !=
    //     IMG_FMT_GRAY8
    //     || rgbImg->width != grayImg->width || rgbImg->height !=
    //     grayImg->height) return img_false;

    uint16_t *rgb = (uint16_t *)rgbImg->img;
    uint8_t *gray = (uint8_t *)grayImg->img;

    for (int y = 0; y < rgbImg->height; y++) {
        for (int x = 0; x < rgbImg->width; x++) {
            // 提取RGB565分量 (优化位操作)
            uint16_t pixel = rgb[x];
            uint8_t r = util_rgb_convert_5_to_8((pixel >> 11) & 0x1F);
            uint8_t g = util_rgb_convert_6_to_8((pixel >> 5) & 0x3F);
            uint8_t b = util_rgb_convert_5_to_8(pixel & 0x1F);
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
    //     grayImg->format != IMG_FMT_GRAY8 || binImg->format !=
    //     IMG_FMT_BIN8 || grayImg->width != binImg->width ||
    //     grayImg->height != binImg->height) return img_false;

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
    // 参数校验（省略）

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

            // 分解为5/6位分量并拓展到8位
            uint8_t r0_8 = util_rgb_convert_5_to_8((rgb0 >> 11) & 0x1F);
            uint8_t g0_8 = util_rgb_convert_6_to_8((rgb0 >> 5) & 0x3F);
            uint8_t b0_8 = util_rgb_convert_5_to_8(rgb0 & 0x1F);
            uint8_t r1_8 = util_rgb_convert_5_to_8((rgb1 >> 11) & 0x1F);
            uint8_t g1_8 = util_rgb_convert_6_to_8((rgb1 >> 5) & 0x3F);
            uint8_t b1_8 = util_rgb_convert_5_to_8(rgb1 & 0x1F);

            // 转换为浮点进行精确的YUV计算（关键部分保持精度）
            float r0_f = (float)r0_8;
            float g0_f = (float)g0_8;
            float b0_f = (float)b0_8;
            float r1_f = (float)r1_8;
            float g1_f = (float)g1_8;
            float b1_f = (float)b1_8;

            // 计算YUV分量（BT.601标准，保持浮点精度）
            float y0 = r0_f * RGB_TO_YUV_R_Y_COEFF +
                       g0_f * RGB_TO_YUV_G_Y_COEFF +
                       b0_f * RGB_TO_YUV_B_Y_COEFF;

            float u =
                (r0_f * RGB_TO_YUV_U_R_COEFF + g0_f * RGB_TO_YUV_U_G_COEFF +
                 b0_f * RGB_TO_YUV_U_B_COEFF) *
                    RGB_SCALE +
                RGB_UV_OFFSET;

            float v =
                (r0_f * RGB_TO_YUV_V_R_COEFF + g0_f * RGB_TO_YUV_V_G_COEFF +
                 b0_f * RGB_TO_YUV_V_B_COEFF) *
                    RGB_SCALE +
                RGB_UV_OFFSET;

            float y1 = r1_f * RGB_TO_YUV_R_Y_COEFF +
                       g1_f * RGB_TO_YUV_G_Y_COEFF +
                       b1_f * RGB_TO_YUV_B_Y_COEFF;

            // 使用快速整数裁剪（比浮点条件判断快）
            uint8_t y0_8 = (uint8_t)(y0 < 0 ? 0 : (y0 > 255 ? 255 : y0));
            uint8_t u_8 = (uint8_t)(u < 0 ? 0 : (u > 255 ? 255 : u));
            uint8_t v_8 = (uint8_t)(v < 0 ? 0 : (v > 255 ? 255 : v));
            uint8_t y1_8 = (uint8_t)(y1 < 0 ? 0 : (y1 > 255 ? 255 : y1));

            // 存储YUV422数据
            yuv[x * 2 + 0] = y0_8; // Y0
            yuv[x * 2 + 1] = u_8;  // U（共享）
            yuv[x * 2 + 2] = y1_8; // Y1
            yuv[x * 2 + 3] = v_8;  // V（共享）
        }
        // 步长处理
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
    // 参数校验（省略）

    uint8_t *yuv = (uint8_t *)yuvImg->img;
    uint16_t *rgb = (uint16_t *)rgbImg->img;
    int width = yuvImg->width;
    int height = yuvImg->height;
    int stride = yuvImg->stride;

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x += 2) {
            // 提取YUV422分量并去偏移
            float Y0 = (float)(yuv[x * 2 + 0]) - YUV_Y_OFFSET;
            float U = (float)(yuv[x * 2 + 1]) - YUV_UV_OFFSET;
            float Y1 = (float)(yuv[x * 2 + 2]) - YUV_Y_OFFSET;
            float V = (float)(yuv[x * 2 + 3]) - YUV_UV_OFFSET;

            // 应用Y范围还原系数
            Y0 *= YUV_SCALE;
            Y1 *= YUV_SCALE;

            // 计算RGB分量（保持浮点精度）
            float r0 = Y0 + V * YUV_TO_RGB_R_V_COEFF;
            float g0 = Y0 - U * YUV_TO_RGB_G_U_COEFF - V * YUV_TO_RGB_G_V_COEFF;
            float b0 = Y0 + U * YUV_TO_RGB_B_U_COEFF;

            float r1 = Y1 + V * YUV_TO_RGB_R_V_COEFF;
            float g1 = Y1 - U * YUV_TO_RGB_G_U_COEFF - V * YUV_TO_RGB_G_V_COEFF;
            float b1 = Y1 + U * YUV_TO_RGB_B_U_COEFF;

            // // 使用位操作
            // // 预计算缩放因子（31/255 ≈ 0.12157，63/255 ≈ 0.24706）
            // // 使用整数乘法和移位替代浮点乘法
            uint16_t r0_5 = util_rgb_convert_8_to_5(util_clip_to_8bitF(r0));
            uint16_t g0_6 = util_rgb_convert_8_to_6(util_clip_to_8bitF(g0));
            uint16_t b0_5 = util_rgb_convert_8_to_5(util_clip_to_8bitF(b0));

            uint16_t r1_5 = util_rgb_convert_8_to_5(util_clip_to_8bitF(r1));
            uint16_t g1_6 = util_rgb_convert_8_to_6(util_clip_to_8bitF(g1));
            uint16_t b1_5 = util_rgb_convert_8_to_5(util_clip_to_8bitF(b1));
            // 组合为RGB565格式
            rgb[x] = (r0_5 << 11) | (g0_6 << 5) | b0_5;
            rgb[x + 1] = (r1_5 << 11) | (g1_6 << 5) | b1_5;
        }
        // 步长处理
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

img_bool G_rgb565_to_hsv24(Img_t *rgbImg, Img_t *hsvImg) {
    uint16_t *rgb = rgbImg->img;
    uint8_t *hsv = hsvImg->img;
    const uint16_t width = rgbImg->width;
    const uint16_t height = rgbImg->height;
    const size_t rgb_stride = rgbImg->stride;
    const size_t hsv_stride = hsvImg->stride;
    for (uint16_t y = 0; y < height; y++) {
        for (uint16_t x = 0; x < width; x++) {
            uint16_t pixel = rgb[x];
            // rgb565拓展到8位
            uint8_t r = util_rgb_convert_5_to_8((pixel >> 11) & 0x1f);
            uint8_t g = util_rgb_convert_6_to_8((pixel >> 5) & 0x3f);
            uint8_t b = util_rgb_convert_5_to_8((pixel) & 0x1f);
            // 输出调试日志（验证用）
            uint8_t max = (util_max_8bit(r, util_max_8bit(g, b)));
            uint8_t min = (util_min_8bit(r, util_min_8bit(g, b)));
            int16_t delta = (int16_t)max - (int16_t)min; // 转换为有符号避免溢出

            float h = 0.0f, s = 0.0f;

            if (delta > 0) {
                // 计算饱和度S（避免浮点除法：S = delta/max →用整数运算优化）
                // 计算饱和度（四舍五入）
                if (max != 0) {
                    s = (float)((delta * 255) + (max / 2)) / max; // 四舍五入
                }
                // 计算色相H（修正符号条件）
                if (max == r) {
                    h = (float)(g - b) * 60.0f / delta;
                    if (g < b)
                        h += 360.0f; // G < B时修正负角度
                } else if (max == g) {
                    h = (float)(b - r) * 60.0f / delta + 120.0f;
                } else { // max == b
                    h = (float)(r - g) * 60.0f / delta + 240.0f;
                }

                // 防御性修正H范围（确保0-360°）
                if (h >= 360.0f)
                    h -= 360.0f;
                if (h < 0.0f)
                    h += 360.0f;
            }

            // 转换为8位并存储
            hsv[x * 3] = (uint8_t)(h / 360.0f * 255.0f + 0.5f);
            hsv[x * 3 + 1] = (uint8_t)(s + 0.5f);
            hsv[x * 3 + 2] = max; // V直接取原始值
        }
        rgb += rgb_stride / rgbImg->format;
        hsv += hsv_stride;
    }
    return img_true;
}

// img_bool G_hsv24_to_rgb565(Img_t *rgbImg, Img_t *hsvImg);
/*****************点运算颜色转换****************/

/*****************点运算图像平滑****************/

img_bool G_gray_add_salt_pepper_noise(Img_t *grayImg, double salt_prob,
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
        }
        gray += grayImg->stride;
    }
    return img_true;
}

img_bool G_gray_medianFilter(Img_t *grayImg) {
    // 参数有效性检查
    if (!grayImg || !grayImg->img || grayImg->format != IMG_FMT_GRAY8) {
        return img_false;
    }

    const uint16_t width = grayImg->width;
    const uint16_t height = grayImg->height;
    const size_t stride = grayImg->stride;
    uint8_t *src = (uint8_t *)grayImg->img;
    uint8_t *dst = (uint8_t *)malloc(stride * height * sizeof(uint8_t));
    if (!dst) {
        return img_false;
    }

    // 定义窗口大小（3x3）
    const int windowSize = 3;
    const int windowArea = windowSize * windowSize;
    for (uint16_t y = 0; y < height; y++) {
        for (uint16_t x = 0; x < width; x++) {
            // 收集窗口内的像素值
            uint8_t window[windowArea];

            img_extract_window(grayImg, x, y, windowSize, window);

            // 使用快速选择算法找到中值
            // 注意：对于3x3窗口，中值是第5大的元素（索引为4）
            dst[y * stride + x] = quickSelectTopK(window, 0, windowArea - 1,
                                                  (windowArea + 1) / 2);
        }
    }

    // 将结果复制回原图像，考虑步长
    for (uint16_t y = 0; y < height; y++) {
        memcpy(&src[y * stride], &dst[y * stride], width * sizeof(uint8_t));
    }
    free(dst);
    return img_true;
}

img_bool G_gray_medianFilter_SortNet(Img_t *grayImg) { // 参数有效性检查
    if (!grayImg || !grayImg->img || grayImg->format != IMG_FMT_GRAY8) {
        return img_false;
    }

    const uint16_t width = grayImg->width;
    const uint16_t height = grayImg->height;
    const size_t stride = grayImg->stride;
    uint8_t *src = (uint8_t *)grayImg->img;
    uint8_t *dst = (uint8_t *)malloc(stride * height * sizeof(uint8_t));
    if (!dst) {
        return img_false;
    }

    // 定义窗口大小（3x3）
    const int windowSize = 3;
    for (uint16_t y = 0; y < height; y++) {
        for (uint16_t x = 0; x < width; x++) {
            // 收集窗口内的像素值
            uint8_t window[windowSize * windowSize];
            img_extract_window(grayImg, x, y, windowSize, window);

            // 使用快速选择算法找到中值
            // 注意：对于3x3窗口，中值是第5大的元素（索引为4）
            sorting_network_9(window);
            dst[y * stride + x] = window[4];
        }
    }

    // 将结果复制回原图像，考虑步长
    for (uint16_t y = 0; y < height; y++) {
        memcpy(&src[y * stride], &dst[y * stride], width * sizeof(uint8_t));
    }
    free(dst);
    return img_true;
}

img_bool G_gray_meanFilter(Img_t *grayImg) {
    if (!grayImg || !grayImg->img || grayImg->format != IMG_FMT_GRAY8) {
        return img_false;
    }

    const uint16_t width = grayImg->width;
    const uint16_t height = grayImg->height;
    const size_t stride = grayImg->stride;
    uint8_t *src = (uint8_t *)grayImg->img;
    uint8_t *dst = (uint8_t *)malloc(stride * height * sizeof(uint8_t));
    if (!dst) {
        return img_false;
    }

    // 定义窗口大小（3x3）
    const uint16_t windowSize = 3;
    const uint16_t windowArea = windowSize * windowSize;
    for (uint16_t y = 0; y < height; y++) {
        for (uint16_t x = 0; x < width; x++) {
            // 收集窗口内的像素值
            uint8_t window[windowArea];
            img_extract_window(grayImg, x, y, windowSize, window);

            // 求取窗口内所有像素的均值
            uint32_t sum;
            for (uint8_t t = 0; t < windowArea; t++) {
                sum += window[t];
            }
            dst[y * stride + x] = (sum) / windowArea;
            // 累加值清零
            sum = 0;
        }
    }

    // 将结果复制回原图像，考虑步长
    for (uint16_t y = 0; y < height; y++) {
        memcpy(&src[y * stride], &dst[y * stride], width * sizeof(uint8_t));
    }
    free(dst);
    return img_true;
}
/*****************点运算图像平滑****************/

/*****************点运算灰度变换****************/

img_bool G_gray_transform_linear(Img_t *grayImg, uint8_t targetMax,
                                 uint8_t targetMin) {

    /*  f(rawMin，rawMax) g(targetMin，targetMax)
     *  f原图，g目标图
     *  g=((targetMax-targetMin)/(rawMax-rawMin)*(f-rawMin))+targetMin
     */

    if (targetMin > targetMax) {
        return img_false;
    }
    // 计算原图灰度范围
    uint8_t rawMax, rawMin;
    uint8_t *gray = grayImg->img;
    if (!img_get_gray_scope(grayImg, &rawMax, &rawMin)) {
        return img_false;
    }
    if (rawMax == rawMin) {
        // 所有像素灰度相同，映射到目标范围的中间值（或根据需求调整）
        uint8_t uniformVal = (targetMax + targetMin) / 2;
        for (uint16_t y = 0; y < grayImg->height; y++) {
            for (uint16_t x = 0; x < grayImg->width; x++) {
                gray[y * grayImg->stride + x] = uniformVal;
            }
        }
        return img_true;
    }

    float scale =
        (float)(targetMax - targetMin) / (rawMax - rawMin); // 避免整数除法
    for (uint16_t y = 0; y < grayImg->height; y++) {
        for (uint16_t x = 0; x < grayImg->width; x++) {
            int32_t newGray =
                (int32_t)((scale * (gray[x] - rawMin)) + targetMin);
            gray[x] = util_clip_to_8bit(newGray);
        }
        gray += grayImg->stride;
    }
    return img_true;
}
img_bool G_gray_transform_log(Img_t *grayImg, double c) {
    uint8_t *gray = grayImg->img;

    // 查表计算，c默认为1
    if (c == 0.0f) {
        if (!is_log_lut_initialized()) {
            init_log_lut();
        }
        // 查表
        for (uint16_t y = 0; y < grayImg->height; y++) {
            for (uint16_t x = 0; x < grayImg->width; x++) {
                gray[x] = log_lut[gray[x]];
            }
            gray += grayImg->stride;
        }
    } else { // 浮点运算
             // 实时计算：s = c * log(1 + r) * 255
        for (uint16_t y = 0; y < grayImg->height; y++) {
            for (uint16_t x = 0; x < grayImg->width; x++) {
                double r = gray[x] / 255.0;     // 归一化输入
                double log_val = log(1 + r);    // 对数计算
                double s = c * log_val * 255.0; // 缩放
                s = util_clip_to_8bitD(s);
                gray[x] = (uint8_t)(s + 0.5); // 四舍五入
            }
            gray += grayImg->stride;
        }
    }
    return img_true;
}
img_bool G_gray_transform_equalizeHist(Img_t *grayImg) {
    uint8_t *gray = grayImg->img;
    uint32_t U32_CDF[256] = {0};
    if (!img_calc_gary_NoNorm_CDF(grayImg, U32_CDF,
                                  (sizeof(U32_CDF) / sizeof(U32_CDF[0])))) {
        return img_false;
    }
    uint32_t totalPiexl = grayImg->width * grayImg->height;
    // cdf(k)=U32_CDF(k)/UINT32_MAX
    // s(k)=round( (256-1) * cdf(k) )
    for (uint16_t y = 0; y < grayImg->height; y++) {
        for (uint16_t x = 0; x < grayImg->width; x++) {
            // 1. 获取对应灰度级的累积像素数（CDF值）
            uint32_t cdf_val = U32_CDF[gray[x]];
            // 2. 计算归一化CDF并映射到0-255（避免浮点运算）
            // 公式：new_val = round(255 * (cdf_val / total_pixels))
            // 用整数运算实现四舍五入：(cdf_val * 255 + total_pixels/2) /
            // total_pixels
            uint32_t new_val =
                ((cdf_val * 255 + (totalPiexl / 2)) / totalPiexl);
            // 4. 更新像素值
            // printf("new(%u):%u\n", x + y * grayImg->stride, new_val);
            gray[x] = new_val;
        }
        gray += grayImg->stride;
    }
    return img_true;
}
img_bool G_gray_transform_equalizeHist_f(Img_t *grayImg) {
    uint8_t *gray = grayImg->img;
    float U32_CDF[256] = {0};
    if (!img_calc_gary_CDF(grayImg, U32_CDF,
                           (sizeof(U32_CDF) / sizeof(U32_CDF[0])))) {
        return img_false;
    }
    // uint32_t totalPiexl = grayImg->width * grayImg->height;
    // cdf(k)=U32_CDF(k)/UINT32_MAX
    // s(k)=round( (256-1) * cdf(k) )
    for (uint16_t y = 0; y < grayImg->height; y++) {
        for (uint16_t x = 0; x < grayImg->width; x++) {
            // 1. 获取对应灰度级的累积像素数（CDF值）
            float cdf_val = U32_CDF[gray[x]];
            // 2. 计算归一化CDF并映射到0-255（避免浮点运算）
            // 公式：new_val = round(255 * (cdf_val / total_pixels))
            // 用整数运算实现四舍五入：(cdf_val * 255 + total_pixels/2) /
            // total_pixels
            float new_val = cdf_val * 255;
            // 4. 更新像素值
            // printf("new(%u):%u\n", x + y * grayImg->stride, new_val);
            gray[x] = util_clip_to_8bitF(new_val);
            gray[x] = new_val;
        }
        gray += grayImg->stride;
    }
    return img_true;
}
/*****************点运算灰度变换****************/

/*****************形态学运算********************/

/**
 * @brief 匹配操作，当目标与结构元素完全重合时，返回前景WHITE_BIN
 * @param img 图像数据
 * @param structElement 结构元素
 * @param size 图像和结构元素大小
 */
static inline uint8_t G_match(uint8_t *img, uint8_t *structElement,
                              size_t size) {
    uint8_t match = WHITE_BIN;
    for (uint16_t i = 0; i < size; i++) {
        // 任意点与结构元素不匹配
        if (img[i] != structElement[i]) {
            match = BLACK_BIN;
            break;
        }
    }
    return match;
}

/**
 * @brief 击中操作，当目标与结构元素有任意点重合时，返回前景WHITE_BIN
 * @param img 图像数据
 * @param structElement 结构元素
 * @param size 图像和结构元素大小
 */
static inline uint8_t G_hit(uint8_t *img, uint8_t *structElement, size_t size) {
    uint8_t hit = BLACK_BIN;
    for (uint8_t i = 0; i < size; i++) {
        // 任意点与结构元素相等
        if (img[i] == structElement[i]) {
            hit = WHITE_BIN;
            break;
        }
    }
    return hit;
}
img_bool G_bin_morph_erosion(Img_t *binImg, uint8_t structElemSize) {
    if (structElemSize == 0 || (structElemSize % 2) == 0) {
        return img_false; // 结构元素大小必须为奇数
    }
    // 创建结构元素
    uint16_t structElementArae = structElemSize * structElemSize;
    uint8_t structElement[structElementArae];
    memset(structElement, WHITE_BIN, sizeof(structElement));

    // 初始化临时数组存储结果
    uint8_t *bin = binImg->img;
    uint8_t *dst =
        (uint8_t *)malloc(binImg->height * binImg->stride * sizeof(uint8_t));
    if (!dst) {
        return img_false;
    }
    memset(dst, WHITE_BIN, binImg->height * binImg->width);

    for (uint16_t y = 0; y < binImg->height; y++) {
        for (uint16_t x = 0; x < binImg->width; x++) {
            // 提取structElemSize x structElemSize窗
            uint8_t imgWindow[structElementArae];
            img_extract_window(binImg, x, y, structElemSize, imgWindow);
            dst[x + y * binImg->stride] =
                G_match(imgWindow, structElement, structElementArae);
        }
    }

    // 将结果复制回原图像，考虑步长
    for (uint16_t y = 0; y < binImg->height; y++) {
        memcpy(&bin[y * binImg->stride], &dst[y * binImg->stride],
               binImg->width * sizeof(uint8_t));
    }
    free(dst);
    return img_true;
}

img_bool G_bin_morph_dilation(Img_t *binImg, uint8_t structElemSize) {
    if (structElemSize == 0 || (structElemSize % 2) == 0) {
        return img_false; // 结构元素大小必须为奇数
    }
    // 创建结构元素
    uint16_t structElementArae = structElemSize * structElemSize;
    uint8_t structElement[structElementArae];
    memset(structElement, WHITE_BIN, sizeof(structElement));

    // 初始化临时数组存储结果
    uint8_t *bin = binImg->img;
    uint8_t *dst =
        (uint8_t *)malloc(binImg->height * binImg->stride * sizeof(uint8_t));
    if (!dst) {
        return img_false;
    }
    memset(dst, WHITE_BIN, binImg->height * binImg->width);

    for (uint16_t y = 0; y < binImg->height; y++) {
        for (uint16_t x = 0; x < binImg->width; x++) {
            // 提取structElemSize x structElemSize窗
            uint8_t imgWindow[structElementArae];
            img_extract_window(binImg, x, y, structElemSize, imgWindow);
            dst[x + y * binImg->stride] =
                G_hit(imgWindow, structElement, structElementArae);
        }
    }

    // 将结果复制回原图像，考虑步长
    for (uint16_t y = 0; y < binImg->height; y++) {
        memcpy(&bin[y * binImg->stride], &dst[y * binImg->stride],
               binImg->width * sizeof(uint8_t));
    }
    free(dst);
    return img_true;
}
/*****************形态学运算********************/

/*****************颜色识别********************/

img_bool G_hsv_threshold_segment(Img_t *hsvImg, Img_t *binImg,
                                 HSV_Threshold *threshold) {
    if (threshold == NULL) {
        return img_false;
    }
    uint16_t width = hsvImg->width;
    uint16_t height = hsvImg->height;
    uint8_t *hsv = hsvImg->img;
    uint8_t *bin = binImg->img;
    for (uint16_t y = 0; y < height; y++) {
        // uint8_t *row_hsv = hsv + y * hsvImg->stride;
        // uint8_t *row_bin = bin + y * binImg->stride;
        for (uint16_t x = 0; x < width; x++) {
            uint8_t h = hsv[x * 3];
            uint8_t s = hsv[x * 3 + 1];
            uint8_t v = hsv[x * 3 + 2];
            // uint8_t *pixel_hsv = row_hsv + x * 3;
            // uint8_t h = pixel_hsv[0]; // H分量（0-255）
            // uint8_t s = pixel_hsv[1]; // S分量（0-255）
            // uint8_t v = pixel_hsv[2]; // V分量（0-255）
            // 检测是否在阈值内
            if (h >= threshold->h_min && h <= threshold->h_max &&
                s >= threshold->s_min && s <= threshold->s_max &&
                v >= threshold->v_min && v <= threshold->v_max) {
                // 目标像素
                bin[x] = WHITE_BIN;
                // row_bin[x] = WHITE_BIN; // 目标像素（白色）
            } else {
                bin[x] = BLACK_BIN;
                // row_bin[x] = BLACK_BIN; // 非目标像素（黑色）
            }
        }
        hsv += hsvImg->stride;
        bin += binImg->stride;
    }

    return img_true;
}
img_bool G_yuv_threshold_segment(Img_t *yuvImg, Img_t *binImg,
                                 YUV_Threshold *threshold) {
    if (threshold == NULL) {
        return img_false;
    }
    uint16_t width = yuvImg->width;
    uint16_t height = yuvImg->height;
    uint8_t *yuv = yuvImg->img;
    uint8_t *bin = binImg->img;
    for (uint16_t y = 0; y < height; y++) {
        for (uint16_t x = 0; x < width; x += 2) {
            // 提取YUV422分量并去偏移
            uint8_t Y0 = (yuv[x * 2 + 0]);
            uint8_t U = (yuv[x * 2 + 1]);
            uint8_t Y1 = (yuv[x * 2 + 2]);
            uint8_t V = (yuv[x * 2 + 3]);

            // 检测第一个像素是否在阈值内
            if (Y0 >= threshold->y_min && Y0 <= threshold->y_max &&
                U >= threshold->u_min && U <= threshold->u_max &&
                V >= threshold->v_min && V <= threshold->v_max) {
                // 目标像素
                bin[x] = WHITE_BIN;
            } else {
                bin[x] = BLACK_BIN;
            }
            // 检测第二个像素是否在阈值内
            if (Y1 >= threshold->y_min && Y1 <= threshold->y_max &&
                U >= threshold->u_min && U <= threshold->u_max &&
                V >= threshold->v_min && V <= threshold->v_max) {
                // 目标像素
                bin[x + 1] = WHITE_BIN;
            } else {
                bin[x + 1] = BLACK_BIN;
            }
        }
        yuv += yuvImg->stride;
        bin += binImg->stride;
    }

    return img_true;
}

/*****************颜色识别********************/