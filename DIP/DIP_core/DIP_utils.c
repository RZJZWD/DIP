#include "DIP_utils.h"
// #include "arm_math.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(PLATFORM_ARM)
// #include "arm_math.h"
#include <arm_acle.h>
#endif
/***********错误检查与错误信息打印****************/

/**
 * @brief 设置错误码
 * @param errorCode 错误码，格式：ERR_IMG_XXX
 */
static void util_setErrCode(util_ErrorCode errorCode);
static util_ErrorCode error_Global;
static util_ErrorOutputFunc util_ErrorOutput;

// 设置错误码
static void util_setErrCode(util_ErrorCode errorCode) {
    error_Global = errorCode;
}
// 错误打印并设置错误码
#define UTIL_PRINT_SET_ERROR(ERRORCODE, INFO)                                  \
    do {                                                                       \
        \                         
        util_setErrCode(ERRORCODE);                                            \
        \ 
        util_ErrorOutput(__FILE__, __LINE__, ERRORCODE, INFO);                 \
    } while (0)
// 错误打印不设置错误码
#define UTIL_PRINT_ERROR(ERRORCODE, INFO)                                      \
    do {                                                                       \
        util_ErrorOutput(__FILE__, __LINE__, ERRORCODE, INFO);                 \
    } while (0)

// 初始化错误输出函数
static void initErrorOutput(void) {
    util_ErrorOutput = util_defaultErrorOutput;
}
util_ErrorCode util_getErrCode(void) { return error_Global; }

// 错误信息表
char *utilErrorMsg[] = {
    "No Error",
    "Init Img_t Fail",
    "Img_t->img pointer Is NULL",
    "Img PixelFormat Error",
    "Img Size Error",
    "ROI ERROR"
    // "HSV threshold error"
};

void util_setErrorOutput(util_ErrorOutputFunc func) {
    static bool initialized = false;
    if (func != NULL) {
        util_ErrorOutput = func;
        initialized = true;
    } else {
        initErrorOutput();
        initialized = true;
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

img_bool img_paramsCheck(const Img_t *img, PixelFormat PixelFormat,
                         img_bool isCheckData) {

    // 检查图像结构体
    if (!img) {
        // util_setErrCode(ERR_IMG_T);
        UTIL_PRINT_SET_ERROR(ERR_IMG_T, NO_INFO);
        return img_false;
    }
    // 检查图像尺寸
    if (img->width == 0 || img->height == 0) {
        // util_setErrCode(ERR_IMG_SIZE);
        UTIL_PRINT_SET_ERROR(ERR_IMG_SIZE, NO_INFO);
        return img_false;
    }
    // 检查图像格式，设置为0则是不检查颜色
    if (PixelFormat != 0 && img->format != PixelFormat) {
        // util_setErrCode(ERR_IMG_FORMAT);
        UTIL_PRINT_SET_ERROR(ERR_IMG_FORMAT, NO_INFO);
        return img_false;
    }
    // 检查图像数据指针，设置为0则是不检查图像指针
    if (isCheckData != 0 && !img->img) {
        // util_setErrCode(ERR_IMG_DATA);
        UTIL_PRINT_SET_ERROR(ERR_IMG_DATA, NO_INFO);
        return img_false;
    }
    return img_true;
}

img_bool img_sizeIsEqualCheck(const Img_t *img1, const Img_t *img2) {
    if (!img1 || !img2) {
        UTIL_PRINT_SET_ERROR(ERR_IMG_DATA, NO_INFO);
        return img_false;
    }
    img_bool ret = (img1->width == img2->width && img1->height == img2->height);
    if (ret == img_false) {
        UTIL_PRINT_SET_ERROR(ERR_IMG_SIZE, "img size is not equal");
    }
    return ret;
}
img_bool img_formatIsEqualCheck(const Img_t *img1, const Img_t *img2) {
    if (!img1 || !img2) {
        UTIL_PRINT_SET_ERROR(ERR_IMG_DATA, NO_INFO);
        return img_false;
    }
    img_bool ret = (img1->format == img2->format);
    if (ret == img_false) {
        UTIL_PRINT_SET_ERROR(ERR_IMG_FORMAT, "pixelformat is not equal");
    }
    return ret;
}

/***********错误检查与错误信息打印****************/

/************DIP内存相关函数**************/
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
    if (!img_paramsCheck(dst, img_false, img_true) ||
        !img_paramsCheck(src, img_false, img_true) ||
        !img_formatIsEqualCheck(dst, src)) {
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
    src->img = NULL;
}
/************DIP内存相关函数**************/

/************创建图像函数*****************/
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
Img_t createAlignedImg(void *srcData, uint16_t width, uint16_t height,
                       uint8_t scaleFactor, PixelFormat format,
                       size_t alignment) {
    Img_t img = {0};
    if (!IS_POWER_OF_TWO(alignment) || srcData == NULL) {
        return img;
    }
    if (scaleFactor < 1 || width < scaleFactor || height < scaleFactor) {
        return img;
    }
    // 使用栈临时变量构建源图像描述（连续存储，无填充）
    Img_t srcImg = {.width = width,
                    .height = height,
                    .format = format,
                    .stride = width * format, // 关键：设置原始步长
                    .img = srcData};

    if (scaleFactor > 1 && format == IMG_FMT_RGB565) {
        // 采样缩放系数大于1，且颜色格式为rgb565
        img = createDownSampleRGB565Img(&srcImg, scaleFactor, alignment);
        // 检查原图像和img成员变量有没有分配到空间
        if (img.img == NULL) {
            return img;
        }
    } else {
        // 采样系数=1，或者颜色格式不为rgb565
        img = createEmptyAlignedImg(width, height, format, alignment);
        // 检查原图像和img成员变量有没有分配到空间
        if (img.img == NULL) {
            return img;
        }
        img_memcpy(&img, &srcImg, 0);
    }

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
    if (!img_paramsCheck(src, img_false, img_true)) {
        return ROI;
    }
    if (x + width > src->width || y + height > src->height) {
        UTIL_PRINT_ERROR(ERR_IMG_ROI, "open ROI window error");
        return ROI;
    }
    ROI.width = width;
    ROI.height = height;
    ROI.format = src->format;
    // 保持原图步长，因为这只是开窗显示而不是拷贝
    ROI.stride = src->stride;
    // 计算起始点地址
    ROI.img = (uint8_t *)src->img + y * src->stride + x * src->format;

    return ROI;
}

Img_t creatRoiImg(const Img_t *src, uint16_t x, uint16_t y, uint16_t width,
                  uint16_t height, size_t alignment) {
    Img_t RoiImg = {0};
    // x必须是alignment的倍数
    // if (IS_ALIGNED(x, alignment)) {
    //     return RoiImg;
    // }
    // 检验
    if (!img_paramsCheck(src, img_false, img_true)) {
        return RoiImg;
    }
    if (x + width > src->width || y + height > src->height) {
        UTIL_PRINT_ERROR(ERR_IMG_ROI, "creat ROI image error");
        return RoiImg;
    }
    RoiImg = createEmptyAlignedImg(width, height, src->format, alignment);
    Img_t RoiWindow = openRoiWindow(src, x, y, width, height);
    img_memcpy(&RoiImg, &RoiWindow, 0);
    return RoiImg;
}
Img_t createDownSampleRGB565Img(const Img_t *rgbImg, uint8_t scaleFactor,
                                size_t alignment) {
    Img_t dst = {0};
    // 检查输入参数有效性
    if (scaleFactor < 1 || rgbImg->width < scaleFactor ||
        rgbImg->height < scaleFactor) {
        return dst;
    }
    if (!img_paramsCheck(rgbImg, IMG_FMT_RGB565, img_true)) {
        return dst;
    }
    // 计算降采样后的尺寸
    uint16_t dst_width = rgbImg->width / scaleFactor;
    uint16_t dst_height = rgbImg->height / scaleFactor;

    // 创建目标图像
    dst =
        createEmptyAlignedImg(dst_width, dst_height, rgbImg->format, alignment);
    if (!dst.img) {
        return dst;
    }
    uint16_t *rgb = rgbImg->img;
    uint16_t *dstImg = dst.img;
    // RGB565图像降采样 - 使用平均值
    for (uint16_t y = 0; y < dst_height; y++) {
        for (uint16_t x = 0; x < dst_width; x++) {
            uint32_t sum_r = 0, sum_g = 0, sum_b = 0;
            uint16_t count = 0;

            // 计算源图像中对应区块的平均值
            for (uint8_t dy = 0; dy < scaleFactor; dy++) {
                uint16_t src_y = y * scaleFactor + dy;
                if (src_y >= rgbImg->height)
                    continue;

                for (uint8_t dx = 0; dx < scaleFactor; dx++) {
                    uint16_t src_x = x * scaleFactor + dx;
                    if (src_x >= rgbImg->width)
                        continue;

                    // 提取RGB565分量
                    uint16_t pixel = rgb[src_x + src_y * (rgbImg->stride / 2)];
                    // rgb565拓展到8位
                    uint8_t r = util_rgb_convert_5_to_8((pixel >> 11) & 0x1f);
                    uint8_t g = util_rgb_convert_6_to_8((pixel >> 5) & 0x3f);
                    uint8_t b = util_rgb_convert_5_to_8((pixel) & 0x1f);

                    sum_r += r;
                    sum_g += g;
                    sum_b += b;
                    count++;
                }
            }

            // 计算平均值并转换回RGB565
            if (count > 0) {
                uint8_t r_avg = sum_r / count;
                uint8_t g_avg = sum_g / count;
                uint8_t b_avg = sum_b / count;

                // 转换回RGB565格式
                uint16_t r_565 = util_rgb_convert_8_to_5(r_avg) << 11;
                uint16_t g_565 = util_rgb_convert_8_to_6(g_avg) << 5;
                uint16_t b_565 = util_rgb_convert_8_to_5(b_avg);

                dstImg[x + y * (dst.stride / 2)] = r_565 | g_565 | b_565;
            }
        }
    }

    return dst;
}
/************创建图像函数*****************/

/***********快速查表的方式转换颜色****************/
// rgb565映射灰度值查找表
uint16_t gray_to_rgb565_lut[256] = {0};
// gray_to_rgb565_lut初始化标志
static img_bool gray_to_rgb565_lut_initialized = img_false;
img_bool is_gray_to_rgb565_lut_initialized(void) {
    return gray_to_rgb565_lut_initialized;
}
void init_rgb565_to_gray_Lut(void) {
    // 首次调用时初始化
    if (!gray_to_rgb565_lut_initialized) {
        // 初始化灰度到RGB565的查找表
        for (int gray = 0; gray < 256; gray++) {
            // 使用移位和加法近似除以255
            // (gray*31)/255 ≈ (gray*31 + 128) >> 8
            uint8_t r = (gray * 31 + 128) >> 8;
            uint8_t g = (gray * 63 + 128) >> 8;
            uint8_t b = (gray * 31 + 128) >> 8;
            gray_to_rgb565_lut[gray] = (r << 11) | (g << 5) | b;
        }
        gray_to_rgb565_lut_initialized = img_true;
    }
}
// 对数变换查找表c=1
uint8_t log_lut[256] = {0};
static img_bool log_lut_initialized = img_false;
img_bool is_log_lut_initialized(void) { return log_lut_initialized; }
void init_log_lut(void) {
    if (!log_lut_initialized) {
        // 预计算LUT：s = log(1 + r) * 255（r为0-255归一化到0-1）
        for (int r = 0; r < 256; r++) {
            double normalized = r / 255.0;        // 归一化输入
            double log_val = log(1 + normalized); // 对数计算（加1避免log(0)）
            double s = log_val * 255.0;
            s = util_clip_to_8bitD(s);       // 饱和处理：限制在[0,255]
            log_lut[r] = (uint8_t)(s + 0.5); // 四舍五入入
        }
        log_lut_initialized = img_true;
    }
}

/**
 * @brief 检查对数变换LUT是否已初始化
 */

/***********快速查表的方式转换颜色****************/

/************统计*******************/

img_bool img_getGrayHistogram(const Img_t *grayImg, uint32_t *his,
                              size_t his_size) {
    // 参数校验
    if (!img_paramsCheck(grayImg, IMG_FMT_GRAY8, img_true)) {
        return img_false;
    }
    if (his == NULL || his_size < 256) {
        return img_false;
    }
    uint8_t *gray = grayImg->img;
    for (uint16_t y = 0; y < grayImg->height; y++) {
        for (uint16_t x = 0; x < grayImg->width; x++) {
            his[gray[x]]++;
        }
        gray += grayImg->stride;
    }
    return img_true;
}
// 镜像处理边界
static inline uint8_t get_pixel_with_mirroring(const Img_t *img, int x, int y) {
    if (img == NULL)
        return img_false;
    int width = img->width;
    int height = img->height;
    // 处理x坐标边界
    if (x < 0) {
        x = -x - 1; // 镜像反射
    } else if (x >= width) {
        x = 2 * width - x - 1; // 镜像反射
    }

    // 处理y坐标边界
    if (y < 0) {
        y = -y - 1; // 镜像反射
    } else if (y >= height) {
        y = 2 * height - y - 1; // 镜像反射
    }

    // 返回处理后的像素值
    uint8_t *src = (uint8_t *)img->img;
    return src[y * img->stride + x];
}
img_bool img_extract_window(const Img_t *img, int center_x, int center_y,
                            int window_size, uint8_t *window) {
    if (img == NULL) {
        return img_false;
    }
    int half_window = window_size / 2;
    int window_index = 0;

    for (int dy = -half_window; dy <= half_window; dy++) {
        for (int dx = -half_window; dx <= half_window; dx++) {
            int nx = center_x + dx;
            int ny = center_y + dy;

            // 使用边界处理函数获取像素值
            window[window_index++] = get_pixel_with_mirroring(img, nx, ny);
        }
    }
    return img_true;
}
img_bool img_get_gray_scope(const Img_t *grayImg, uint8_t *max, uint8_t *min) {
    if (!img_paramsCheck(grayImg, IMG_FMT_GRAY8, img_true)) {
        return img_false;
    }
    uint32_t his[256] = {0};
    if (!img_getGrayHistogram(grayImg, his, 256)) {
        return img_false;
    }
    uint8_t max_raw = 255, min_raw = 0;
    // 寻找最大灰度值（从255递减，找到第一个存在的灰度值）
    for (int i = 255; i >= 0; i--) {
        if (his[i] > 0) {
            max_raw = (uint8_t)i;
            break;
        }
    }
    // 寻找最小灰度值（从0递增，找到第一个存在的灰度值）
    for (int i = 0; i < 256; i++) {
        if (his[i] > 0) {
            min_raw = (uint8_t)i;
            break;
        }
    }
    *max = max_raw;
    *min = min_raw;

    return img_true;
}
img_bool img_calc_gary_NoNorm_CDF(const Img_t *grayImg, uint32_t *CDFarr,
                                  size_t CDFarr_size) {
    if (!img_paramsCheck(grayImg, IMG_FMT_GRAY8, img_true)) {
        return img_false;
    }
    if (CDFarr == NULL || CDFarr_size < 256) {
        return img_false;
    }
    // 检查宽高乘积是否溢出uint32_t
    if (grayImg->width > 0 && grayImg->height > (UINT32_MAX / grayImg->width)) {
        return img_false; // 宽高乘积超过UINT32_MAX，无法计算
    }
    uint32_t his[256] = {0};
    if (!img_getGrayHistogram(grayImg, his, 256)) {
        return img_false;
    }

    CDFarr[0] = his[0];
    for (uint16_t t = 1; t < 256; t++) {
        CDFarr[t] = CDFarr[t - 1] + his[t];
    }
    return img_true;
}

// #include <stdio.h>
img_bool img_calc_gary_CDF(const Img_t *grayImg, float *CDFarr,
                           size_t CDFarr_size) {
    if (!img_paramsCheck(grayImg, IMG_FMT_GRAY8, img_true)) {
        return img_false;
    }
    if (CDFarr == NULL || CDFarr_size < 256) {
        return img_false;
    }
    // 检查宽高乘积是否溢出uint32_t
    if (grayImg->width > 0 && grayImg->height > (UINT32_MAX / grayImg->width)) {
        return img_false; // 宽高乘积超过UINT32_MAX，无法计算
    }
    uint32_t totalPiexl = grayImg->width * grayImg->height;
    uint32_t his[256] = {0};
    if (!img_getGrayHistogram(grayImg, his, 256)) {
        return img_false;
    }

    CDFarr[0] = (float)his[0] / totalPiexl;
    for (uint16_t t = 1; t < 256; t++) {
        CDFarr[t] = CDFarr[t - 1] + (float)his[t] / totalPiexl;
        // printf("cdf[%u]:%f\n", t, CDFarr[t]);
    }
    return img_true;
}

// #include <stdio.h>
uint16_t img_find_connected_components(const Img_t *maskImg, BlockInfo_t *block,
                                       uint16_t minArea) {
    if (block == NULL) {
        return 0;
    }
    uint16_t width = maskImg->width;
    uint16_t height = maskImg->height;
    uint16_t stride = maskImg->stride;
    uint8_t *img = maskImg->img;
    // 一般情况下，最大区域数不会超过图像总像素的1/4
    uint32_t max_label = (stride * height) / 4;
    // 初始化并查集
    uint16_t parent[max_label];
    uint8_t rank[max_label];
    UnionFind_t uf;
    unionFind_init(&uf, parent, rank, max_label);
    // 初始化连通标记
    uint16_t labels[stride * height];
    memset(labels, 0, sizeof(labels)); // 初始化为0
    uint16_t next_label = 1;
    uint16_t blockNum = 0;
    // 初始化连通块信息
    BlockInfo_t temp_blocks[max_label];
    //  第一遍扫描，分配标签并记录等价关系
    for (uint16_t y = 0; y < height; y++) {
        for (uint16_t x = 0; x < width; x++) {
            uint32_t index = y * stride + x;
            // 跳过背景元素
            if (img[index] == 0) {
                continue;
            }
            // 检查左边和上边的像素
            uint16_t left_label = (x > 0) ? labels[index - 1] : 0;
            uint16_t top_label = (y > 0) ? labels[index - stride] : 0;

            if (left_label == 0 && top_label == 0) {
                // 新标签
                labels[index] = next_label;
                temp_blocks[next_label].id = next_label;
                temp_blocks[next_label].min_x = x;
                temp_blocks[next_label].min_y = y;
                temp_blocks[next_label].max_x = x;
                temp_blocks[next_label].max_y = y;
                temp_blocks[next_label].centroid_x = x;
                temp_blocks[next_label].centroid_y = y;
                temp_blocks[next_label].area = 1;
                next_label++;
            } else if (left_label != 0 && top_label == 0) {
                // 继承左方标签
                labels[index] = left_label;
                temp_blocks[left_label].area++;
                temp_blocks[left_label].centroid_x += x;
                temp_blocks[left_label].centroid_y += y;
                if (x < temp_blocks[left_label].min_x)
                    temp_blocks[left_label].min_x = x;
                if (x > temp_blocks[left_label].max_x)
                    temp_blocks[left_label].max_x = x;
                if (y < temp_blocks[left_label].min_y)
                    temp_blocks[left_label].min_y = y;
                if (y > temp_blocks[left_label].max_y)
                    temp_blocks[left_label].max_y = y;
            } else if (left_label == 0 && top_label != 0) {
                // 继承上方标签
                labels[index] = top_label;
                temp_blocks[top_label].area++;
                temp_blocks[top_label].centroid_x += x;
                temp_blocks[top_label].centroid_y += y;
                if (x < temp_blocks[top_label].min_x)
                    temp_blocks[top_label].min_x = x;
                if (x > temp_blocks[top_label].max_x)
                    temp_blocks[top_label].max_x = x;
                if (y < temp_blocks[top_label].min_y)
                    temp_blocks[top_label].min_y = y;
                if (y > temp_blocks[top_label].max_y)
                    temp_blocks[top_label].max_y = y;
            } else {
                // 左方和上方都有标签，取较小值并记录等价关系
                uint16_t min_label =
                    (left_label < top_label) ? left_label : top_label;
                labels[index] = min_label;
                temp_blocks[min_label].area++;
                temp_blocks[min_label].centroid_x += x;
                temp_blocks[min_label].centroid_y += y;
                if (x < temp_blocks[min_label].min_x)
                    temp_blocks[min_label].min_x = x;
                if (x > temp_blocks[min_label].max_x)
                    temp_blocks[min_label].max_x = x;
                if (y < temp_blocks[min_label].min_y)
                    temp_blocks[min_label].min_y = y;
                if (y > temp_blocks[min_label].max_y)
                    temp_blocks[min_label].max_y = y;

                // 记录等价关系
                if (left_label != top_label) {
                    unionFind_union(&uf, left_label, top_label);
                }
            }
        }
    }
    // // 第一遍扫描后，打印 labels 数组
    // printf("Labels array:\n");
    // for (uint16_t y = 0; y < height; y++) {
    //     for (uint16_t x = 0; x < width; x++) {
    //         uint32_t index = y * stride + x;
    //         printf("%d ", labels[index]);
    //     }
    //     printf("\n");
    // }
    // // 打印 next_label
    // printf("next_label: %d\n", next_label);

    // // 在合并等价区域前添加调试输出
    // printf("Before merging:\n");
    // for (uint16_t i = 1; i < next_label; i++) {
    //     printf("Label %d: area=%d, centroid=(%d,%d), bbox=(%d,%d)-(%d,%d)\n",
    //     i,
    //            temp_blocks[i].area, temp_blocks[i].centroid_x,
    //            temp_blocks[i].centroid_y, temp_blocks[i].min_x,
    //            temp_blocks[i].min_y, temp_blocks[i].max_x,
    //            temp_blocks[i].max_y);
    // }

    // 重新映射标签并合并等价区域
    for (uint16_t i = 1; i < next_label; i++) {
        uint16_t root = unionFind_find(&uf, i);
        if (root != i) {
            // 合并到根区域
            temp_blocks[root].area += temp_blocks[i].area;
            temp_blocks[root].centroid_x += temp_blocks[i].centroid_x;
            temp_blocks[root].centroid_y += temp_blocks[i].centroid_y;

            if (temp_blocks[i].min_x < temp_blocks[root].min_x)
                temp_blocks[root].min_x = temp_blocks[i].min_x;
            if (temp_blocks[i].min_y < temp_blocks[root].min_y)
                temp_blocks[root].min_y = temp_blocks[i].min_y;
            if (temp_blocks[i].max_x > temp_blocks[root].max_x)
                temp_blocks[root].max_x = temp_blocks[i].max_x;
            if (temp_blocks[i].max_y > temp_blocks[root].max_y)
                temp_blocks[root].max_y = temp_blocks[i].max_y;
        }
    }
    // // 在合并等价区域后添加调试输出
    // printf("After merging:\n");
    // for (uint16_t i = 1; i < next_label; i++) {
    //     uint16_t root = unionFind_find(&uf, i);
    //     printf("Label %d -> Root %d: area=%d\n", i, root,
    //            temp_blocks[root].area);
    // }
    // 计算质心并过滤小区域
    for (uint16_t i = 1; i < next_label; i++) {
        uint16_t root = unionFind_find(&uf, i);
        if (root == i && temp_blocks[i].area >= minArea) {
            // 计算质心
            temp_blocks[i].centroid_x /= temp_blocks[i].area;
            temp_blocks[i].centroid_y /= temp_blocks[i].area;

            // 添加到结果
            block[blockNum++] = temp_blocks[i];
            if (blockNum >= max_label)
                break; // 防止溢出
        }
    }
    return blockNum;
}
BlockInfo_t restoreOneBlockInfo(const BlockInfo_t *block, uint8_t scaleFactor,
                                uint16_t originalWidth, uint16_t originalHeight,
                                img_bool checkBoundary) {
    BlockInfo_t restored = *block; // 复制原始结构体

    // 检查输入参数有效性
    if (scaleFactor < 1) {
        return restored; // 返回原始数据
    }

    // 还原边界框坐标
    restored.min_x = block->min_x * scaleFactor;
    restored.min_y = block->min_y * scaleFactor;
    restored.max_x = (block->max_x + 1) * scaleFactor - 1; // 确保边界正确
    restored.max_y = (block->max_y + 1) * scaleFactor - 1; // 确保边界正确

    // // 扩展半个降采样块
    // uint8_t expansion = scaleFactor / 2;
    // if (restored.min_x >= expansion)
    //     restored.min_x -= expansion;
    // if (restored.min_y >= expansion)
    //     restored.min_y -= expansion;
    // restored.max_x += expansion;
    // restored.max_y += expansion;

    // 还原质心坐标
    restored.centroid_x = block->centroid_x * scaleFactor + scaleFactor / 2;
    restored.centroid_y = block->centroid_y * scaleFactor + scaleFactor / 2;

    // 还原面积 (面积与缩放因子的平方成正比)
    restored.area = block->area * scaleFactor * scaleFactor;

    // 如果需要，进行边界检查
    if (checkBoundary) {
        // 确保不超出原始图像边界
        if (restored.min_x >= originalWidth)
            restored.min_x = originalWidth - 1;
        if (restored.min_y >= originalHeight)
            restored.min_y = originalHeight - 1;
        if (restored.max_x >= originalWidth)
            restored.max_x = originalWidth - 1;
        if (restored.max_y >= originalHeight)
            restored.max_y = originalHeight - 1;

        if (restored.centroid_x >= originalWidth)
            restored.centroid_x = originalWidth - 1;
        if (restored.centroid_y >= originalHeight)
            restored.centroid_y = originalHeight - 1;

        // 确保最小坐标不大于最大坐标
        if (restored.min_x > restored.max_x) {
            uint16_t temp = restored.min_x;
            restored.min_x = restored.max_x;
            restored.max_x = temp;
        }

        if (restored.min_y > restored.max_y) {
            uint16_t temp = restored.min_y;
            restored.min_y = restored.max_y;
            restored.max_y = temp;
        }
    }

    return restored;
}
void restoreBlocksInfo(BlockInfo_t *blocks, uint16_t numBlocks,
                       uint8_t scaleFactor, uint16_t originalWidth,
                       uint16_t originalHeight, BlockInfo_t *restoredBlocks,
                       img_bool checkBoundary) {
    if (blocks == NULL) {
        return;
    }
    for (uint16_t i = 0; i < numBlocks; i++) {
        restoredBlocks[i] =
            restoreOneBlockInfo(&blocks[i], scaleFactor, originalWidth,
                                originalHeight, checkBoundary);
    }
}
/************统计*******************/

/***************算法工具*************** */

inline void utils_swapU8(uint8_t *a, uint8_t *b) {
    uint8_t temp = *a;
    *a = *b;
    *b = temp;
}

// 排序网络实现
void sorting_network_9(uint8_t arr[9]) {
// 使用已知最优的9元素排序网络（25次比较）
#define SORT(i, j)                                                             \
    if (arr[i] > arr[j]) {                                                     \
        uint8_t t = arr[i];                                                    \
        arr[i] = arr[j];                                                       \
        arr[j] = t;                                                            \
    }

    // 排序网络步骤
    SORT(0, 1);
    SORT(3, 4);
    SORT(6, 7);
    SORT(1, 2);
    SORT(4, 5);
    SORT(7, 8);
    SORT(0, 1);
    SORT(3, 4);
    SORT(6, 7);
    SORT(0, 3);
    SORT(3, 6);
    SORT(0, 3);
    SORT(1, 4);
    SORT(4, 7);
    SORT(1, 4);
    SORT(2, 5);
    SORT(5, 8);
    SORT(2, 5);
    SORT(1, 3);
    SORT(2, 6);
    SORT(2, 3);
    SORT(4, 7);
    SORT(5, 8);
    SORT(5, 7);
    SORT(4, 6);
    SORT(5, 6);
    SORT(4, 5);

#undef SORT
}

static int partition(uint8_t arr[], int left, int right) {
    // 选择最右侧元素作为分区基准
    uint8_t pivot = arr[right];
    int i = left - 1;

    for (int j = left; j < right; j++) {
        // 如果当前元素小于等于基准
        if (arr[j] <= pivot) {
            i++;
            utils_swapU8(&arr[i], &arr[j]);
        }
    }
    utils_swapU8(&arr[i + 1], &arr[right]);
    return i + 1;
}
uint8_t quickSelectTopK(uint8_t arr[], int left, int right, int k) {
    if (arr == NULL) {
        return 0;
    }
    // 目标值索引
    int target = (right + 1) - k;
    while (left <= right) {
        // 获取一次排序的分区基准下标
        int pivotIndex = partition(arr, left, right);
        if (pivotIndex == target) {
            return arr[pivotIndex];
        } else if (pivotIndex < target) {
            left = pivotIndex + 1;
        } else {
            right = pivotIndex - 1;
        }
    }
}

img_bool unionFind_init(UnionFind_t *uf, uint16_t parent[], uint8_t rank[],
                        uint16_t capacity) {
    // 参数校验
    if (uf == NULL || parent == NULL || rank == NULL || capacity == 0) {
        return img_false;
    }
    uf->capacity = capacity;
    uf->parent = parent;
    uf->rank = rank;
    for (uint16_t i = 0; i < capacity; i++) {
        uf->parent[i] = i;
        uf->rank[i] = 0;
    }
    return img_true;
}
uint16_t unionFind_find(UnionFind_t *uf, uint16_t x) {
    if (uf == NULL || x >= uf->capacity) {
        return x;
    }
    while (uf->parent[x] != x) {
        uf->parent[x] = uf->parent[uf->parent[x]]; // 路径压缩
        x = uf->parent[x];
    }
    return x;
}
void unionFind_union(UnionFind_t *uf, uint16_t x, uint16_t y) {
    // 边界检查
    if (x >= uf->capacity || y >= uf->capacity)
        return;
    uint16_t rootx = unionFind_find(uf, x);
    uint16_t rooty = unionFind_find(uf, y);

    if (rootx == rooty) {
        return;
    }
    // 按秩合并
    if (uf->rank[rootx] < uf->rank[rooty]) {
        uf->parent[rootx] = rooty;
    } else if (uf->rank[rootx] > uf->rank[rooty]) {
        uf->parent[rooty] = rootx;
    } else {
        uf->parent[rooty] = rootx;
        uf->rank[rootx]++;
    }
}
/***************算法工具****************/

/***************字节处理工具************/
inline uint8_t util_rgb_convert_5_to_8(uint8_t value) {
    return (value << 3) | (value >> 2);
}

inline uint8_t util_rgb_convert_6_to_8(uint8_t value) {
    return (value << 2) | (value >> 4);
}

inline uint8_t util_rgb_convert_8_to_5(uint8_t value) {
    return (value * 31 + 127) / 255; // 相当于 value * (31.0/255.0) 四舍五入
}

inline uint8_t util_rgb_convert_8_to_6(uint8_t value) {
    return (value * 63 + 127) / 255; // 相当于 value * (63.0/255.0) 四舍五入
}
inline uint8_t util_clip_to_8bitF(float value) {
    float clipped = fmaxf(value, 0.0f); // 下溢裁剪为0
    clipped = fminf(clipped, 255.0f);   // 上溢裁剪为255
    return (uint8_t)(clipped + 0.5f);   // 四舍五入到最近整数
    // #if defined(PLATFORM_GENERIC)
    //     float clipped = fmaxf(value, 0.0f); // 下溢裁剪为0
    //     clipped = fminf(clipped, 255.0f);   // 上溢裁剪为255
    //     return (uint8_t)(clipped + 0.5f);   // 四舍五入到最近整数
    // #elif defined(PLATFORM_ARM)
    //     int32_t temp = (int32_t)(value + 0.5f);          // 四舍五入
    //     int32_t saturated = __builtin_arm_usat(temp, 8); // 硬件饱和
    //     return (uint8_t)saturated;
    // #endif
}
inline uint8_t util_clip_to_8bitD(double value) {
    float clipped = fmax(value, 0.0f); // 下溢裁剪为0
    clipped = fmin(clipped, 255.0f);   // 上溢裁剪为255
    return (uint8_t)(clipped + 0.5f);  // 四舍五入到最近整数
    // #if defined(PLATFORM_GENERIC)
    //     float clipped = fmax(value, 0.0f); // 下溢裁剪为0
    //     clipped = fmin(clipped, 255.0f);   // 上溢裁剪为255
    //     return (uint8_t)(clipped + 0.5f);  // 四舍五入到最近整数
    // #elif defined(PLATFORM_ARM)
    //     int32_t temp = (int32_t)(value + 0.5f);          // 四舍五入
    //     int32_t saturated = __builtin_arm_usat(temp, 8); // 硬件饱和
    //     return (uint8_t)saturated;
    // #endif
}
inline uint8_t util_clip_to_8bit(int value) {
    return (uint8_t)(value < 0 ? 0 : (value > 255 ? 255 : value));
    // #if defined(PLATFORM_GENERIC)
    //     return (uint8_t)(value < 0 ? 0 : (value > 255 ? 255 : value));
    // #elif defined(PLATFORM_ARM)
    //     // 1. 直接使用int32_t类型（与USAT输入匹配）
    //     int32_t temp = (int32_t)value;
    //     // 2. 饱和到8位无符号范围（0-255）
    //     int32_t saturated = __builtin_arm_usat(temp, 8);

    //     return (uint8_t)saturated;
    // #endif
}
inline uint8_t util_max_8bit(uint8_t a, uint8_t b) { return (a > b) ? a : b; }
inline uint8_t util_min_8bit(uint8_t a, uint8_t b) { return (a < b) ? a : b; }

inline uint8_t img_match_8bit(uint8_t *img, uint8_t *structElement,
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

inline uint8_t img_hit_8bit(uint8_t *img, uint8_t *structElement, size_t size) {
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
inline uint16_t img_swap_16bit(uint16_t value) {
#if defined(PLATFORM_GENERIC)
    return (value >> 8) | (value << 8);
#elif defined(PLATFORM_ARM)
    return __revsh(value);
#endif
}
/***************字节处理工具************/
