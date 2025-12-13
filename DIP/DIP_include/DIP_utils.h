#ifndef _DIP_UTILS_H_
#define _DIP_UTILS_H_

#ifdef __cplusplus
extern "C" {
#endif

// #include "DIP_def.h"
#include "DIP_type.h"
#include <stdbool.h>

// 检查指针是否对齐 align必须是2的幂次
#define IS_ALIGNED_PTR(ptr, align) (((uintptr_t)(ptr) & ((align) - 1)) == 0)
// 检查参数n是否是align的倍数
#define IS_ALIGNED(n, align) (((n) & ((align) - 1)) == 0)
// 检查是否为2的幂次
#define IS_POWER_OF_TWO(n) ((n & (n - 1)) == 0)
// 获取rgb565像素，按平台提取，通用平台不需要这个，直接拿大端量就可以了
#if PLATFOR_IS_BIG_ENDIAN
#define GET_RGB565_PIXEL(pixel) pixel
#else
#define GET_RGB565_PIXEL(pixel) img_swap_16bit(pixel)
#endif
// 校验函数错误码
typedef enum {
    ERR_NO_ERROR = 0,   // 无错误
    ERR_IMG_T = 1,      // Img_t结构体初始化错误
    ERR_IMG_DATA = 2,   // img图像指针错误
    ERR_IMG_FORMAT = 3, // 图像颜色格式错误
    ERR_IMG_SIZE = 4,   // 图像尺寸错误
    ERR_IMG_ROI = 5,    // ROI错误
    // ERR_IMG_HSV_THRESHOLD = 6, // hsv阈值错误
    ERR_IMG_ALL, // 总错误数
} util_ErrorCode;

extern char *utilErrorMsg[];
// 错误打印函数指针：util库
typedef void (*util_ErrorOutputFunc)(char *file, int line,
                                     util_ErrorCode errorCode,
                                     const char *info);

// infoBuffer大小
#define INFO_SIZE 128
// 没有info信息
#define NO_INFO NULL
/***************底层工具************/
/**
 * @brief 计算目标图像的步长，只用到Img_t的宽度和颜色格式
 * @param img 目标图像
 * @param alignment
 * 对齐字节数，必须必须是2的幂次，一般默认填入ALIGNMENT，在DIP_type.h
 * @return 目标图像的步长
 */
size_t calculateImgStride(Img_t *img, size_t alignment);
/**
 * @brief 带步长的内存设置
 * @param dst   目标图像对象
 * @param value 设置的值
 */
void img_memset(Img_t *dst, int value);

/**
 * @brief 带步长的内存复制
 * @param dst 目标图像
 * @param src 源图像
 * @param value 尺寸不同时的填充值，0黑色，1白色
 */
void img_memcpy(Img_t *dst, const Img_t *src, int value);
/**
 * @brief 释放图片申请的内存空间
 * @param src 原图像
 */
void img_free(Img_t *src);

/**
 * @brief 创建字节对齐图像，图像信息必须与图像文件srcData的信息完全符合
 * 不再使用所创建的图片时请务必调用img_free()
 * @param srcData   图像数组，一般是紧凑图像
 * @param width     图像宽度，严格等于原图宽度
 * @param height    图像高度，严格等于原图宽度
 * @param scaleFactor
 * 降采样系数，尺寸缩小到原来的scaleFactor倍，1则不降采样，只支持rgb565
 * @param format    图像颜色格式，目前支持八位灰度GRAY8，十六位真色彩RGB565
 * @param alignment
 * 对齐字节数，必须必须是2的幂次，一般默认填入ALIGNMENT，在DIP_type.h
 * @return
 * 返回字节对齐且填充行的图像
 */
Img_t createAlignedImg(void *srcData, uint16_t width, uint16_t height,
                       uint8_t scaleFactor, PixelFormat format,
                       size_t alignment);
/**
 * @brief
 * 创建空的字节对齐图像，如果用来转换颜色，图像信息必须与原图的信息完全符合
 * 不再使用所创建的图片时请务必调用img_free()
 * @param width     图像宽度，严格等于原图宽度
 * @param height    图像高度，严格等于原图宽度
 * @param format    图像颜色格式，目前支持八位灰度GRAY8，十六位真色彩RGB565
 * @param alignment
 * 对齐字节数，必须必须是2的幂次，一般默认填入ALIGNMENT，在DIP_type.h，不对齐就选1
 * @return
 * 返回字节对齐且填充行的图像img对象
 */
Img_t createEmptyAlignedImg(uint16_t width, uint16_t height, PixelFormat format,
                            size_t alignment);
/**
 * @brief 开ROI窗口，零拷贝方式，不需要调用img_free()
 * @param src 原图
 * @param x ROI区域左上角x坐标
 * @param y ROI区域左上角y坐标
 * @param width ROI区域宽度
 * @param height ROI区域高度
 * @return img_t对象，结构体图像指针指向计算后的ROI起始点
 */
Img_t openRoiWindow(const Img_t *src, uint16_t x, uint16_t y, uint16_t width,
                    uint16_t height);
/**
 * @brief 创建ROI图片并拷贝数据，结束时需要调用img_free()
 * @param src 原图
 * @param x ROI区域左上角x坐标
 * @param y ROI区域左上角y坐标
 * @param width ROI区域宽度
 * @param height ROI区域高度
 * @param alignment
 * 对齐字节数，必须必须是2的幂次，一般默认填入ALIGNMENT，在DIP_type.h，不对齐就选1
 * @return img_t对象
 */
Img_t creatRoiImg(const Img_t *src, uint16_t x, uint16_t y, uint16_t width,
                  uint16_t height, size_t alignment);
/**
 * @brief 创建RGB565降采样图片，结束时需要调用img_free()
 * @param src 原图
 * @param scaleFactor 降采样系数，尺寸缩小到原来的scaleFactor倍，1则不降采样
 * @param alignment
 * 对齐字节数，必须必须是2的幂次，一般默认填入ALIGNMENT，在DIP_type.h，不对齐就选1
 * @return Img_t图像
 */
Img_t createDownSampleRGB565Img(const Img_t *rgbImg, uint8_t scaleFactor,
                                size_t alignment);
/*************错误信息处理************/

/**
 * @brief 返回上一次的错误码
 * @param NULL
 * @return 错误码
 */
util_ErrorCode util_getErrCode(void);
/**
 * @brief 设置错误输出函数
 * @param func 函数
 */
void util_setErrorOutput(util_ErrorOutputFunc func);

/**
 * @brief 默认错误输出函数，printf方式
 * @param file 文件名
 * @param line 行号
 * @param error 错误码
 * @param info 自定义附加信息，没有则传入NO_INFO
 */
void util_defaultErrorOutput(char *file, int line, util_ErrorCode errorCode,
                             const char *info);
/**
 * @brief 检查图像参数是否合法，内部会打印错误码
 * @param img img结构体
 * @param PixelFormat 颜色格式，传入img_false不检查颜色格式
 * @param isCheckData 是否检查图像数据指针
 * @return 合法返回img_true，不合法返回img_false
 */
img_bool img_paramsCheck(const Img_t *img, PixelFormat PixelFormat,
                         img_bool isCheckData);
/**
 * @brief 检查图像宽高是否一致
 * @param img1 图一结构体
 * @param img2 图二结构体
 * @return 合法返回img_true，不合法返回img_false
 */
img_bool img_sizeIsEqualCheck(const Img_t *img1, const Img_t *img2);
/**
 * @brief 检查图像颜色格式是否一致
 * @param img1 图一结构体
 * @param img2 图二结构体
 * @return 合法返回img_true，不合法返回img_false
 */
img_bool img_formatIsEqualCheck(const Img_t *img1, const Img_t *img2);
/*************错误信息处理************/

/************创建颜色查表***********/

// 灰度映射rgb查表
extern uint16_t gray_to_rgb565_lut[256];
/**
 * @brief 查询gray_to_rgb565_lut_initialized变量
 * @return img_bool 已初始化返回img_true
 */
img_bool is_gray_to_rgb565_lut_initialized(void);
/**
 * @brief 初始化灰度映射RGB565表
 */
void init_rgb565_to_gray_Lut(void);

// 对数变换查找表c=1
extern uint8_t log_lut[256];
/**
 * @brief 查询log_lut_initialized变量
 * @return img_bool 已初始化返回img_true
 */
img_bool is_log_lut_initialized(void);
/**
 * @brief 初始化对数变换查找表（LUT）缩放常数c=1
 */
void init_log_lut(void);
/************创建颜色查表***********/

/************统计*******************/

/**
 * @brief 计算灰度直方图
 * @param grayImg 灰度图
 * @param his 存储灰度直方图数据的数组
 * @param his_size 灰度直方图大小，sizeof(his) / sizeof(his[0])
 * @return img_bool 成功返回img_true
 */
img_bool img_getGrayHistogram(const Img_t *grayImg, uint32_t *his,
                              size_t his_size);

/**
 * @brief 获取window_size大小的窗内指定位置像素，边界使用镜像处理
 * @param img 图像结构体
 * @param center_x 待处理像素的x坐标
 * @param center_y 待处理像素的y坐标
 * @param window_size 窗大小，3x3窗口传入3，5x5窗口传入5
 * @param window 保存窗内像素的数组，大小为window_size^2
 * @return img_bool 成功返回img_true
 */
img_bool img_extract_window(const Img_t *img, int center_x, int center_y,
                            int window_size, uint8_t *window);

/**
 * @brief 获取灰度图的灰度范围
 * @param grayImg 灰度图
 * @param max 存储灰度最大值
 * @param min 存储灰度最小值
 * @return * uint8_t
 */
img_bool img_get_gray_scope(const Img_t *grayImg, uint8_t *max, uint8_t *min);
/**
 * @brief
 * 计算未归一化的灰度累积像素数，32位存储，使用时请手动归一化到概率，适合小图像
 * @param grayImg 灰度图
 * @param CDFarr cdf数组，u32位，适用于大部分图像大小
 * @param CDFarr_size cdf长度，一般与灰度级数相同 sizeof(U32_CDF) /
 * sizeof(U32_CDF[0])
 * @return img_bool
 */
img_bool img_calc_gary_NoNorm_CDF(const Img_t *grayImg, uint32_t *CDFarr,
                                  size_t CDFarr_size);
/**
 * @brief 计算归一化的灰度累积像素数
 * @param grayImg 灰度图
 * @param CDFarr cdf数组，浮点数
 * @param CDFarr_size cdf长度，一般与灰度级数相同 sizeof(CDF) /
 * sizeof(CDF[0])
 * @return img_bool
 */
img_bool img_calc_gary_CDF(const Img_t *grayImg, float *CDFarr,
                           size_t CDFarr_size);

/**
 * @brief 寻找连通区域，四连通
 * @param maskImg 二值掩码图像
 * @param block 连通块
 * @param blockNum 连通数量
 * @param minArea 连通区域最小尺寸
 * @return 连通区数量
 */
uint16_t img_find_connected_components(const Img_t *maskImg, BlockInfo_t *block,
                                       uint16_t minArea);

/**
 * @brief 恢复单个连通区信息块
 * @param block 连通区信息块
 * @param scaleFactor 降采样系数
 * @param originalWidth 原图宽度
 * @param originalHeight 原图高度
 * @param checkBoundary 是否校验边界，img_true校验
 * @return * BlockInfo_t
 */
BlockInfo_t restoreOneBlockInfo(const BlockInfo_t *block, uint8_t scaleFactor,
                                uint16_t originalWidth, uint16_t originalHeight,
                                img_bool checkBoundary);

/**
 * @brief 批量恢复连通区信息块
 * @param blocks 连通区信息块
 * @param numBlocks 色块数量
 * @param scaleFactor 降采样系数
 * @param originalWidth 原图宽度
 * @param originalHeight 原图高度
 * @param restoredBlocks 恢复后的连通区信息块，大小一般为色块数量
 * @param checkBoundary 是否校验边界，img_true校验
 * @return * void
 */
void restoreBlocksInfo(BlockInfo_t *blocks, uint16_t numBlocks,
                       uint8_t scaleFactor, uint16_t originalWidth,
                       uint16_t originalHeight, BlockInfo_t *restoredBlocks,
                       img_bool checkBoundary);
/***************算法工具*************** */

/**
 * @brief 交换两数组(八位)
 * @param a 数组a
 * @param b 数组b
 */
void utils_swapU8(uint8_t *a, uint8_t *b);

/**
 * @brief 3x3排序网络
 * @param arr 传入数组并排序
 */
void sorting_network_9(uint8_t arr[9]);

/**
 * @brief 快速选择第k大的元素，lomuto划分
 * @param arr 数组
 * @param left 左边界
 * @param right 右边界
 * @param k
 * @return uint8_t
 */
uint8_t quickSelectTopK(uint8_t arr[], int left, int right, int k);

/**
 * @brief 初始化并查集
 * @param uf 并查集数据结构体
 * @param parent 父节点数组指针
 * @param rank 秩数组，也就是树的层数
 * @param capacity 容量=数组大小
 * @return img_bool
 */
img_bool unionFind_init(UnionFind_t *uf, uint16_t parent[], uint8_t rank[],
                        uint16_t capacity);

/**
 * @brief 并查集寻找根节点，带路径压缩
 * @param uf 并查集数据结构体
 * @param x 子节点
 * @return 根节点索引
 */
uint16_t unionFind_find(UnionFind_t *uf, uint16_t x);

/**
 * @brief 并查集合并
 * @param uf 并查集数据结构体
 * @param x 合并集1
 * @param y 合并集2
 */
void unionFind_union(UnionFind_t *uf, uint16_t x, uint16_t y);
/***************字节处理工具************/
// 定义内联函数进行RGB565到RGB888的转换
/**
 * @brief rgb5位颜色分量扩展到8位
 * @param value 分量
 * @return uint8_t 8位分量
 */
uint8_t util_rgb_convert_5_to_8(uint8_t value);
/**
 * @brief rgb6位颜色分量扩展到8位
 * @param value 分量
 * @return uint8_t 8位分量
 */
uint8_t util_rgb_convert_6_to_8(uint8_t value);

/**
 * @brief rgb8位颜色分量缩小到5位
 * @param value 分量
 * @return uint8_t 8位分量
 */
uint8_t util_rgb_convert_8_to_5(uint8_t value);
/**
 * @brief rgb8位颜色分量缩小到6位
 * @param value 分量
 * @return uint8_t 8位分量
 */
uint8_t util_rgb_convert_8_to_6(uint8_t value);
/**
 * @brief 浮点数快速裁剪到0-255范围
 * @param value 浮点数
 * @return uint8_t 8位数据
 */
uint8_t util_clip_to_8bitF(float value);
/**
 * @brief 浮点数快速裁剪到0-255范围
 * @param value 浮点数
 * @return uint8_t 8位数据
 */
uint8_t util_clip_to_8bitD(double value);
/**
 * @brief 整型快速裁剪到0-255范围
 * @param value 整型
 * @return uint8_t 8位数据
 */
uint8_t util_clip_to_8bit(int value);
/**
 * @brief 选出两数中最大的（8位）
 * @param a 数a
 * @param b 数b
 * @return 最大值
 */
uint8_t util_max_8bit(uint8_t a, uint8_t b);
/**
 * @brief 选出两数中最小的（8位）
 * @param a 数a
 * @param b 数b
 * @return 最小值
 */
uint8_t util_min_8bit(uint8_t a, uint8_t b);

/**
 * @brief 匹配操作，当目标与结构元素完全重合时，返回前景WHITE_BIN
 * @param img 图像数据
 * @param structElement 结构元素
 * @param size 图像和结构元素大小
 */
uint8_t img_match_8bit(uint8_t *img, uint8_t *structElement, size_t size);

/**
 * @brief 击中操作，当目标与结构元素有任意点重合时，返回前景WHITE_BIN
 * @param img 图像数据
 * @param structElement 结构元素
 * @param size 图像和结构元素大小
 */
uint8_t img_hit_8bit(uint8_t *img, uint8_t *structElement, size_t size);

/**
 * @brief 字节交换函数（16位）处理大小端问题
 * @param value 16位数据
 * @return uint16_t 交换结果
 */
uint16_t img_swap_16bit(uint16_t value);
/***************字节处理工具************/

/***************位图压缩****************/

/***************位图压缩****************/

#ifdef __cplusplus
}
#endif
#endif