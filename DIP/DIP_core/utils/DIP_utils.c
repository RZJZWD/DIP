#include "DIP_utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
char *utilErrorMsg[] = {"No Error",
                        "Init Img_t Fail",
                        "Img_t->img pointer Is NULL",
                        "Img PixelFormat Error",
                        "Img Size Error",
                        "ROI ERROR"};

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
/************创建图像函数*****************/

/***********快速查表的方式转换颜色****************/
// 使用LUT避免重复计算
uint16_t rgb565_to_gray_lut[256] = {0};
// rgb565_to_gray_lut是否初始化
img_bool rgb565_to_gray_lut_initialized = img_false;
// 查询rgb565_to_gray_lut_initialized变量
img_bool isGrayLutInit(void) { return rgb565_to_gray_lut_initialized; }
void init_rgb565_to_gray_Lut(void) {
    // 首次调用时初始化
    if (!rgb565_to_gray_lut_initialized) {
        // 初始化灰度到RGB565的查找表
        for (int gray = 0; gray < 256; gray++) {
            // 使用移位和加法近似除以255
            // (gray*31)/255 ≈ (gray*31 + 128) >> 8
            uint8_t r = (gray * 31 + 128) >> 8;
            uint8_t g = (gray * 63 + 128) >> 8;
            uint8_t b = (gray * 31 + 128) >> 8;
            rgb565_to_gray_lut[gray] = (r << 11) | (g << 5) | b;
        }
        rgb565_to_gray_lut_initialized = img_true;
    }
}
/***********快速查表的方式转换颜色****************/

/************统计*******************/
img_bool img_calcGrayHistogram(Img_t *grayImg, uint8_t *his, size_t his_size) {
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
// 镜像提取边界
static inline uint8_t get_pixel_with_mirroring(Img_t *img, int x, int y) {
    // 处理x坐标边界
    if (x < 0) {
        x = -x - 1; // 镜像反射
    } else if (x >= img->width) {
        x = 2 * img->width - x - 1; // 镜像反射
    }

    // 处理y坐标边界
    if (y < 0) {
        y = -y - 1; // 镜像反射
    } else if (y >= img->height) {
        y = 2 * img->height - y - 1; // 镜像反射
    }

    // 返回处理后的像素值
    uint8_t *src = (uint8_t *)img->img;
    return src[y * img->stride + x];
}
img_bool extract_window(Img_t *img, int center_x, int center_y, int window_size,
                        uint8_t *window) {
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
}

/***************算法工具*************** */
// 交换函数
static inline void swap(uint8_t *a, uint8_t *b) {
    uint8_t temp = *a;
    *a = *b;
    *b = temp;
}

// 排序网络实现
void sorting_network_9(uint8_t arr[9]) {
// 使用已知最优的9元素排序网络（25次比较）
#define SWAP(i, j)                                                             \
    if (arr[i] > arr[j]) {                                                     \
        uint8_t t = arr[i];                                                    \
        arr[i] = arr[j];                                                       \
        arr[j] = t;                                                            \
    }

    // 排序网络步骤
    SWAP(0, 1);
    SWAP(3, 4);
    SWAP(6, 7);
    SWAP(1, 2);
    SWAP(4, 5);
    SWAP(7, 8);
    SWAP(0, 1);
    SWAP(3, 4);
    SWAP(6, 7);
    SWAP(0, 3);
    SWAP(3, 6);
    SWAP(0, 3);
    SWAP(1, 4);
    SWAP(4, 7);
    SWAP(1, 4);
    SWAP(2, 5);
    SWAP(5, 8);
    SWAP(2, 5);
    SWAP(1, 3);
    SWAP(2, 6);
    SWAP(2, 3);
    SWAP(4, 7);
    SWAP(5, 8);
    SWAP(5, 7);
    SWAP(4, 6);
    SWAP(5, 6);
    SWAP(4, 5);

#undef SWAP
}

static int partition(uint8_t arr[], int left, int right) {
    // 选择最右侧元素作为分区基准
    uint8_t pivot = arr[right];
    int i = left - 1;

    for (int j = left; j < right; j++) {
        // 如果当前元素小于等于基准
        if (arr[j] <= pivot) {
            i++;
            swap(&arr[i], &arr[j]);
        }
    }
    swap(&arr[i + 1], &arr[right]);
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