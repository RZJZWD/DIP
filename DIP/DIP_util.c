#include "DIP_util.h"
#include "DIP_def.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/********静态变量及函数********/
/**
 * @brief 设置错误码
 * @param errorCode 错误码，格式：ERR_IMG_XXX
 */
static void util_setErrCode(util_ErrorCode errorCode);
static util_ErrorCode error_Global;
static util_ErrorOutputFunc util_ErrorOutput;
// 错误打印宏展开
#define UTIL_PRINT_ERROR(ERRORCODE, INFO)                                      \
    do {                                                                       \
        \                         
        util_setErrCode(ERRORCODE);                                            \
        \ 
        util_ErrorOutput(__FILE__, __LINE__, ERRORCODE, INFO);                 \
    } while (0)
/********静态变量及函数********/

size_t calculateImgStride(Img_t *img, size_t alignment) {
    const size_t rawStride = img->width * img->format;
    // 如果字节对齐大于1字节
    if (alignment > 1) {
        // 计算需要填充的字段，位运算
        const size_t padding =
            (alignment - (rawStride & (alignment - 1))) & (alignment - 1);
        return rawStride + padding;
    }
    return rawStride;
}

void img_memset(Img_t *dst, int value) {
    // 检查目标图像
    if (!dst || !dst->img)
        return;
    // 如果没有填充字节
    const size_t dstBPP = dst->width * dst->format;
    if (dstBPP == dst->stride) {
        memset(dst->img, value, dst->stride * dst->height);
    } else {
        uint8_t *d = dst->img;
        for (uint16_t t = 0; t < dst->height; t++) {
            memset(d, value, dst->stride);
            d += dst->stride;
        }
    }
}
void img_memcpy(Img_t *dst, const Img_t *src, int value) {
    // 检查目标图像和原图像
    // if (!dst || !dst->img || !src || !src->img)
    //     return;
    // // 检查颜色格式
    // if (dst->format != src->format)
    //     return;
    if (!img_paramsIsValidate(dst, img_false, img_true) ||
        !img_paramsIsValidate(src, img_false, img_true) ||
        !img_formatIsEqual(dst, src)) {
        return;
    }

    // 取两图像最小的宽度作为复制高度
    const uint16_t copyWidth =
        (dst->width <= src->width) ? dst->width : src->width;
    // 取两图像最小的高度作为复制高度
    const uint16_t copyHeight =
        (dst->height <= src->height) ? dst->height : src->height;

    // 有效行字节数，按这个字节数复制不越界
    const size_t copyLineBytes = src->format * copyWidth;

    uint8_t *dImg = dst->img;
    const uint8_t *sImg = src->img;
    for (uint16_t t = 0; t < copyHeight; t++) {
        memcpy(dImg, sImg, copyLineBytes);
        // 如果目标图像步长大于源图像步长，且目标步长大于有效复制字节数
        if ((dst->stride > copyLineBytes)) {
            // 填充每行剩余字节为value0黑色，1白色
            memset(dImg + copyLineBytes, value, dst->stride - copyLineBytes);
        }

        dImg += dst->stride;
        sImg += src->stride;
    }

    // 如果目标图像高度大于复制的行数，填充剩余行
    if (dst->height > copyHeight) {
        for (uint16_t t = copyHeight; t < dst->height; t++) {
            memset(dImg, value, dst->stride);
            dImg += dst->stride;
        }
    }
}
void img_free(Img_t *src) {
    if (!src || !src->img) {
        return;
    }
    DIP_align_free(src->img);
}
Img_t createAlignedImg(void *srcData, uint16_t width, uint16_t height,
                       PixelFormat format, size_t alignment) {
    Img_t img = {0};
    if (!IS_POWER_OF_TWO(alignment)) {
        return img;
    }
    img = createEmptyAlignedImg(width, height, format, alignment);
    // 检查原图像和img成员变量有没有分配到空间
    if (srcData == NULL || img.img == NULL) {
        return img;
    }

    // 使用栈临时变量构建源图像描述（连续存储，无填充）
    Img_t srcImg = {.width = width,
                    .height = height,
                    .format = format,
                    .stride = width * format, // 关键：设置原始步长
                    .img = srcData};
    img_memcpy(&img, &srcImg, 0);

    return img;
}

Img_t createEmptyAlignedImg(uint16_t width, uint16_t height, PixelFormat format,
                            size_t alignment) {
    // 创建没有图像指向的img
    Img_t img = {0};
    img.width = width;
    img.height = height;
    img.format = format;
    // 检查原图像
    if (!IS_POWER_OF_TWO(alignment)) {
        return img;
    }
    // 计算步长
    img.stride = calculateImgStride(&img, alignment);
    // 动态申请对齐内存
    const size_t totalSize = img.stride * img.height;
    img.img = DIP_align_malloc(totalSize, alignment);
    if (img.img == NULL) {
        // 内存分配失败
        img_memset(&img, 0);
        return img;
    }
    return img;
}
Img_t openRoiWindow(const Img_t *src, uint16_t x, uint16_t y, uint16_t width,
                    uint16_t height) {

    Img_t ROI = {0};
    // 检验
    if (!img_paramsIsValidate(src, img_false, img_true)) {
        return ROI;
    }
    if (x + width > src->width || y + height > src->height) {
        UTIL_PRINT_ERROR(ERR_IMG_ROI, NO_INFO);
        return ROI;
    }
    // x,width要匹配最邻近的字节对称位置
    ROI.width = width;
    ROI.height = height;
    ROI.format = src->format;
    // 保持原图步长，因为这只是开窗显示而不是拷贝
    ROI.stride = src->stride;
    // 计算起始点地址
    ROI.img = (uint8_t *)src->img + y * src->stride + x * src->format;

    return ROI;
}

// Img_t creatRoiImg(const Img_t *src, uint16_t x, uint16_t y, uint16_t width,
//                   uint16_t height);

/***********错误检查与错误信息打印****************/

static util_ErrorCode error_Global = ERR_NO_ERROR;
static util_ErrorOutputFunc util_ErrorOutput = util_defaultErrorOutput;
// 设置错误码

static void util_setErrCode(util_ErrorCode errorCode) {
    error_Global = errorCode;
}
util_ErrorCode util_getErrCode(void) { return error_Global; }

// 错误信息表
char *utilErrorMsg[] = {"No Error",
                        "Init Img_t Fail",
                        "Img_t->img pointer Is NULL",
                        "Img PixelFormat Error",
                        "Img Size Error",
                        "ROI ERROR"};

void img_setErrorOutput(util_ErrorOutputFunc func) {
    if (func != NULL) {
        util_ErrorOutput = func;
    } else {
        util_ErrorOutput = util_defaultErrorOutput;
    }
}
void util_defaultErrorOutput(char *file, int line, util_ErrorCode errorCode,
                             const char *info) {
    // 检查错误码是否存在
    if (errorCode >= ERR_NO_ERROR && errorCode < ERR_IMG_ALL) {
        // 检查info是否有效
        if (info != NULL && info[0] != '\0') {
            char infoBuffer[INFO_SIZE];
            snprintf(infoBuffer, INFO_SIZE, info);
            printf("[util] %s:%d %s userInfo:%s\n", file, line,
                   utilErrorMsg[errorCode], infoBuffer);
        } else {
            printf("[util] %s:%d %s\n", file, line, utilErrorMsg[errorCode]);
        }
    } else {
        printf("[util] %s:%d Unknown error code: %d\n", file, line, errorCode);
    }
}

img_bool img_paramsIsValidate(const Img_t *img, PixelFormat PixelFormat,
                              img_bool isCheckData) {

    // 检查图像结构体
    if (!img) {
        // util_setErrCode(ERR_IMG_T);
        UTIL_PRINT_ERROR(ERR_IMG_T, NO_INFO);
        return img_false;
    }
    // 检查图像尺寸
    if (img->width == 0 || img->height == 0) {
        // util_setErrCode(ERR_IMG_SIZE);
        UTIL_PRINT_ERROR(ERR_IMG_SIZE, NO_INFO);
        return img_false;
    }
    // 检查图像格式，设置为0则是不检查颜色
    if (PixelFormat != 0 && img->format != PixelFormat) {
        // util_setErrCode(ERR_IMG_FORMAT);
        UTIL_PRINT_ERROR(ERR_IMG_FORMAT, NO_INFO);
        return img_false;
    }
    // 检查图像数据指针，设置为0则是不检查图像指针
    if (isCheckData != 0 && !img->img) {
        // util_setErrCode(ERR_IMG_DATA);
        UTIL_PRINT_ERROR(ERR_IMG_DATA, NO_INFO);
        return img_false;
    }
    return img_true;
}

img_bool img_sizeIsEqual(const Img_t *img1, const Img_t *img2) {
    if (!img1 || !img2) {
        return img_false;
    }
    img_bool ret = (img1->width == img2->width && img1->height == img2->height);
    return ret;
}
img_bool img_formatIsEqual(const Img_t *img1, const Img_t *img2) {
    if (!img1 || !img2) {
        return img_false;
    }
    img_bool ret = (img1->format == img2->format);
    return ret;
}
/***************************灰度转RGB*************************************/
/**
 *可以使用gray_to_rgb565函数来封装lcd显示灰度图，或者自行封装
 * 这里提供了灰度转rgb的查表函数，如果要使用的话请在初始化中添加
 * 自封装lcd显示灰度，也就是根据灰度图查表得到对应rgb值然后写到显示缓冲区
 */
// 使用静态LUT避免重复计算
static uint16_t gray_lut[256] = {0};
// gray_lut是否初始化
static img_bool gray_lut_initialized = img_false;
void init_gray_lut(void) {
    // 首次调用时初始化
    if (!gray_lut_initialized) {
        // 初始化灰度到RGB565的查找表
        for (int gray = 0; gray < 256; gray++) {
            // 使用移位和加法近似除以255
            // (gray*31)/255 ≈ (gray*31 + 128) >> 8
            uint8_t r = (gray * 31 + 128) >> 8;
            uint8_t g = (gray * 63 + 128) >> 8;
            uint8_t b = (gray * 31 + 128) >> 8;
            gray_lut[gray] = (r << 11) | (g << 5) | b;
        }
        gray_lut_initialized = img_true;
    }
}
// 查询gray_lut_initialized变量
static img_bool isGrayLutInit(void) { return gray_lut_initialized; }
img_bool gray_to_rgb565(const Img_t *grayImg, uint16_t *rgb565Array) {
    // 参数有效性检查
    // if (!grayImg || !grayImg->img || grayImg->format != IMG_FMT_GRAY8 ||
    //     !rgb565Array) {
    //     return img_false;
    // }
    if (!img_paramsIsValidate(grayImg, IMG_FMT_GRAY8, img_true)) {
        return img_false;
    }
    if (!rgb565Array) {
        return img_false;
    }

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
            rgb_row[x] = gray_lut[gray_row[x]];
        }
    }

    return img_true;
}

/*****************点运算颜色转换****************/
img_bool rgb565_to_gray(Img_t *rgbImg, Img_t *grayImg) {
    // 验证参数有效性
    // if (!rgbImg || !grayImg || !rgbImg->img || !grayImg->img ||
    //     rgbImg->format != IMG_FMT_RGB565 || grayImg->format != IMG_FMT_GRAY8
    //     || rgbImg->width != grayImg->width || rgbImg->height !=
    //     grayImg->height) return img_false;
    if (!img_paramsIsValidate(rgbImg, IMG_FMT_RGB565, img_true) ||
        !img_paramsIsValidate(grayImg, IMG_FMT_GRAY8, img_true) ||
        !img_sizeIsEqual(rgbImg, grayImg)) {
        return img_false;
    }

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
            // 使用整数运算避免浮点
            gray[x] = (uint8_t)((r * 19595 + g * 38469 + b * 7472) >> 16);
        }
        rgb += (rgbImg->stride / rgbImg->format); // 按步长跳转
        gray += grayImg->stride;
    }
    return img_true;
}
img_bool gray_to_bin(Img_t *grayImg, Img_t *binImg, uint8_t threshold,
                     colorInvert isInvert) {
    // if (!grayImg || !binImg || !grayImg->img || !binImg->img ||
    //     grayImg->format != IMG_FMT_GRAY8 || binImg->format != IMG_FMT_BIN ||
    //     grayImg->width != binImg->width || grayImg->height != binImg->height)
    //     return img_false;
    if (!img_paramsIsValidate(grayImg, IMG_FMT_GRAY8, img_true) ||
        !img_paramsIsValidate(binImg, IMG_FMT_BIN, img_true) ||
        !img_sizeIsEqual(grayImg, binImg)) {
        return img_false;
    }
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
img_bool rgb565_to_yuv422(Img_t *rgbImg, Img_t *yuvImg) {
    // 参数校验
    if (!img_paramsIsValidate(rgbImg, IMG_FMT_RGB565, img_true) ||
        !img_paramsIsValidate(yuvImg, IMG_FMT_YUYV, img_true) ||
        !img_sizeIsEqual(rgbImg, yuvImg)) {
        return img_false;
    }
    uint16_t *rgb = (uint16_t *)rgbImg->img;
    uint8_t *yuv = (uint8_t *)yuvImg->img;
    // 处理YU像素
    for (int y = 0; y < rgbImg->height; y++) {
        for (int x = 0; x < rgbImg->width; x += 2) { // 每次处理两个像素
            // 提取第一个像素（x）的RGB565分量
            uint16_t pixel0 = rgb[x];
            uint8_t r0 = (pixel0 >> 11) & 0x1F; // 5位R → 0-31
            uint8_t g0 = (pixel0 >> 5) & 0x3F;  // 6位G → 0-63
            uint8_t b0 = pixel0 & 0x1F;         // 5位B → 0-31
            // 扩展为8位（线性缩放）
            r0 = (r0 << 3) | (r0 >> 2); // 5→8位：31→255
            g0 = (g0 << 2) | (g0 >> 4); // 6→8位：63→255
            b0 = (b0 << 3) | (b0 >> 2); // 5→8位：31→255
            // 计算Y0分量（BT.601）
            uint8_t Y0 = ((r0 * 19595 + g0 * 38469 + b0 * 7472) >> 16) & 0xFF;

            // 提取第二个像素（x+1）的RGB565分量
            uint16_t pixel1 = rgb[x + 1];
            uint8_t r1 = (pixel1 >> 11) & 0x1F;
            uint8_t g1 = (pixel1 >> 5) & 0x3F;
            uint8_t b1 = pixel1 & 0x1F;
            // 扩展为8位
            r1 = (r1 << 3) | (r1 >> 2);
            g1 = (g1 << 2) | (g1 >> 4);
            b1 = (b1 << 3) | (b1 >> 2);
            // 计算Y1分量
            uint8_t Y1 = ((r1 * 19595 + g1 * 38469 + b1 * 7472) >> 16) & 0xFF;
            int U, V;
            // 使用位移处理精度不够导致灰度显示错误，故采用特殊情况处理
#define rgb2yuv_pre 3

            int isGray0 =
                (abs(r0 - g0) <= rgb2yuv_pre && abs(g0 - b0) <= rgb2yuv_pre);
            int isGray1 =
                (abs(r1 - g1) <= rgb2yuv_pre && abs(g1 - b1) <= rgb2yuv_pre);
            if (isGray0 && isGray1) {
                // 两个像素都是灰度值，直接设置U=V=128
                U = 128;
                V = 128;
            } else {
                // 计算U分量（共享给x和x+1）
                // 公式：U = 128 + 0.492*(B_avg - Y_avg)，近似为整数运算
                int B_avg = (b0 + b1) >> 1;
                int Y_avg = (Y0 + Y1) >> 1;
                U = 128 + ((B_avg * 359 - Y_avg * 449) >>
                           8); // 0.492≈359/720, 0.449≈449/1000

                // 计算V分量（共享给x和x+1）
                // 公式：V = 128 + 0.877*(R_avg - Y_avg)，近似为整数运算
                int R_avg = (r0 + r1) >> 1;
                V = 128 + ((R_avg * 911 - Y_avg * 720) >>
                           8); // 0.877≈911/1000, 0.720≈720/1000
                // 限制U/V在0-255范围内
                U = (U < 0) ? 0 : (U > 255) ? 255 : U;
                V = (V < 0) ? 0 : (V > 255) ? 255 : V;
            }

            // 写入YUYV格式：Y0 U0 Y1 V1（每个四元组占4字节）
            yuv[x * 2 + 0] = Y0;         // Y0
            yuv[x * 2 + 1] = (uint8_t)U; // U
            yuv[x * 2 + 2] = Y1;         // Y1
            yuv[x * 2 + 3] = (uint8_t)V; // V
        }
        // 按步长跳转，因为rgb这里转为16位，所以要除以2
        rgb += (rgbImg->stride / rgbImg->format);
        yuv += yuvImg->stride;
    }
    return img_true;
}

img_bool yuv422_to_rgb565(Img_t *yuvImg, Img_t *rgbImg) {
    // 参数校验
    if (!img_paramsIsValidate(rgbImg, IMG_FMT_RGB565, img_true) ||
        !img_paramsIsValidate(yuvImg, IMG_FMT_YUYV, img_true) ||
        !img_sizeIsEqual(rgbImg, yuvImg)) {
        return img_false;
    }
    uint16_t *rgb = (uint16_t *)rgbImg->img;
    uint8_t *yuv = (uint8_t *)yuvImg->img;
    for (int y = 0; y < yuvImg->height; y++) {
        for (int x = 0; x < yuvImg->width; x += 2) { // 每次处理两个像素
            // ---------------- 提取 YUV 分量（YUYV 格式） ----------------
            // 当前像素对的四元组：[Y0, U0, Y1, V0]（4字节）
            uint8_t Y0 = yuv[x * 2 + 0]; // 像素 0 的 Y
            uint8_t Y1 = yuv[x * 2 + 2]; // 像素 1 的 Y
            uint8_t U = yuv[x * 2 + 1];  // 共享的 U
            uint8_t V = yuv[x * 2 + 3];  // 共享的 V
            int r0, r1, g0, g1, b0, b1;
            uint16_t rgb0, rgb1;
            // 使用位移处理精度不够导致灰度显示错误，故采用特殊情况处理
            // 检查是否为中性色 (U和V接近128)
            // 使用更宽松的条件检测中性色

#define yuv2rgb_pre 3
            int isNeutral =
                (abs(U - 128) <= yuv2rgb_pre && abs(V - 128) <= yuv2rgb_pre);
            if (isNeutral) {
                // 中性色，直接使用Y值作为RGB
                // 由于Y值可能不是完全相等的，我们需要确保R=G=B
                // 将Y值转换为RGB565格式的灰度值

                // 如果在DIP_Init()中初始化gray_lut
                if (isGrayLutInit()) {
                    rgb0 = gray_lut[Y0];
                    rgb1 = gray_lut[Y1];
                } else {
                    uint8_t gray0 = Y0;
                    uint8_t gray1 = Y1;
                    r0 = (gray0 * 31 + 128) >> 8;
                    g0 = (gray0 * 63 + 128) >> 8;
                    b0 = (gray0 * 31 + 128) >> 8;
                    r1 = (gray1 * 31 + 128) >> 8;
                    g1 = (gray1 * 63 + 128) >> 8;
                    b1 = (gray1 * 31 + 128) >> 8;
                    rgb0 = (r0 << 11) | (g0 << 5) | b0;
                    rgb1 = (r1 << 11) | (g1 << 5) | b1;
                }
            } else {
                // -------------------- YUV 转 RGB（BT.601 标准）
                // ---------------- YUV 范围：Y∈[16,235],
                // U/V∈[16,240]（标清视频标准） 转换为 RGB 范围 [0,255]
                int y0 = ((Y0 - 16) * 298) >> 8; // 等效 (Y0-16)*255/219
                int y1 = ((Y1 - 16) * 298) >> 8;
                // 计算Y分量偏移
                // int y0 = Y0 - 16;
                // int y1 = Y1 - 16;
                // -------------------- 计算 RGB 分量（BT.601
                // 标准）---------------- R = Y + 1.402*(V-128) →
                // 用整数乘法+右移替代浮点
                r0 = y0 + (((V - 128) * COEF_V_R) >> 8);
                r1 = y1 + (((V - 128) * COEF_V_R) >> 8);

                // G = Y - 0.344*(U-128) - 0.714*(V-128)
                // G分量计算修正
                g0 =
                    y0 - ((((U - 128) * COEF_U_G) + (V - 128) * COEF_V_G) >> 8);
                g1 =
                    y1 - ((((U - 128) * COEF_U_G) + (V - 128) * COEF_V_G) >> 8);

                // B = Y + 1.772*(U-128)
                b0 = y0 + (((U - 128) * COEF_U_B) >> 8);
                b1 = y1 + (((U - 128) * COEF_U_B) >> 8);

                // -------------------- 限制 RGB 范围到 [0,255] ----------------
                r0 = (r0 < 0) ? 0 : (r0 > 255) ? 255 : r0;
                g0 = (g0 < 0) ? 0 : (g0 > 255) ? 255 : g0;
                b0 = (b0 < 0) ? 0 : (b0 > 255) ? 255 : b0;

                r1 = (r1 < 0) ? 0 : (r1 > 255) ? 255 : r1;
                g1 = (g1 < 0) ? 0 : (g1 > 255) ? 255 : g1;
                b1 = (b1 < 0) ? 0 : (b1 > 255) ? 255 : b1;
                // -------------------- 转换为 RGB565（5位R,6位G,5位B）
                // ---------------- 公式：RGB565 = ((R >> 3) << 11) | ((G >> 2)
                // << 5) | (B >> 3)
                rgb0 = ((r0 >> 3) << 11) | ((g0 >> 2) << 5) | (b0 >> 3);
                rgb1 = ((r1 >> 3) << 11) | ((g1 >> 2) << 5) | (b1 >> 3);
            }

            // -------------------- 存储 RGB565 数据 ----------------
            rgb[x] = rgb0;     // 像素 0 的 RGB565
            rgb[x + 1] = rgb1; // 像素 1 的 RGB565
        }
        // 按步长跳转，因为rgb这里转为16位，所以要除以2
        rgb += (rgbImg->stride / rgbImg->format);
        yuv += yuvImg->stride;
    }
    return img_true;
}

img_bool yuv422_to_gray(Img_t *yuvImg, Img_t *grayImg) {
    // 参数校验
    if (!img_paramsIsValidate(yuvImg, IMG_FMT_YUYV, img_true) ||
        !img_paramsIsValidate(grayImg, IMG_FMT_GRAY8, img_true) ||
        !img_sizeIsEqual(yuvImg, grayImg)) {
        return img_false;
    }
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
img_bool addSaltPepperNoise(Img_t *grayImg, double salt_prob,
                            double pepper_prob) {
    if (!img_paramsIsValidate(grayImg, IMG_FMT_GRAY8, img_true)) {
        return img_false;
    }
    if ((salt_prob + pepper_prob) > 0.5) {
        UTIL_PRINT_ERROR(ERR_IMG_ALL, "salt and pepper too big");
        return img_false;
    }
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
        }
        gray += grayImg->stride;
    }
    return img_true;
}
img_bool medianFilter(Img_t *grayImg) {
    if (!img_paramsIsValidate(grayImg, IMG_FMT_GRAY8, img_true)) {
        return img_false;
    }
    uint8_t *gray = (uint8_t *)grayImg->img;
    int width = grayImg->width;
    int height = grayImg->height;
    int stride = grayImg->stride;
    // 3x3窗口的9个像素索引（行优先）
    const int dx[] = {-1, 0, 1, -1, 0, 1, -1, 0, 1};
    const int dy[] = {-1, -1, -1, 0, 0, 0, 1, 1, 1};
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            uint8_t medianFilterBuffer[9];
            int index = 0;
            // 3x3窗口
            for (int i = 0; i < 9; i++) {
                int nx = x + dx[i]; // 以左上（0，0）为起点
                int ny = y + dy[i];
                // 边界处理，对角镜像
                //  x = {0, width - 1},
                //  y = {0, height - 1}
                if (nx < 0)
                    nx = -nx - 1;
                else if (nx >= width)
                    nx = 2 * width - nx - 1;
                if (ny < 0)
                    ny = -ny - 1;
                else if (ny >= height)
                    ny = 2 * height - ny - 1;
                medianFilterBuffer[index++] = gray[nx + ny * stride];
            }
            // 冒泡排序
            uint8_t temp;
            for (int i = 0; i < 8; i++) {
                for (int j = 0; j < 8 - i; j++) {
                    if (medianFilterBuffer[j] > medianFilterBuffer[j + 1]) {
                        uint8_t temp = medianFilterBuffer[j];
                        medianFilterBuffer[j] = medianFilterBuffer[j + 1];
                        medianFilterBuffer[j + 1] = temp;
                    }
                }
            }
            // 选择中间值写入像素
            // gray[x] = medianFilterBuffer[4];
            gray[y * stride + x] = medianFilterBuffer[4];
        }
        // gray += grayImg->stride;
    }
    return img_true;
}
img_bool medianFilter_Fast(Img_t *grayImg);