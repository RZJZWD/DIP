#include "DIP.h"
#include "DIP_algorithms.h"
#include "DIP_utils.h"
#include "RC16bitgrayImg.h"
#include "RCbinaryImg.h"
#include "RCimg.h"
#include "RCimg2.h"
#include "img.h"
#include "lcd_simulator.h"
#include <stdio.h>

#define WIDTH 320
#define HEIGHT 176
const HSV_Threshold green_threshold = {
    .h_min = 60,  // 色相下限（覆盖黄绿色）
    .h_max = 120, // 色相上限（覆盖青绿色）
    .s_min = 80,  // 饱和下限（允许浅绿）
    .s_max = 255, // 饱和上限（纯绿色）
    .v_min = 80,  // 明度下限（允许暗绿）
    .v_max = 255  // 明度上限（最亮绿色）
};
const HSV_Threshold yellow_threshold = {
    .h_min = 30,  // 色相下限（覆盖橙黄）
    .h_max = 70,  // 色相上限（覆盖浅黄/亮黄）
    .s_min = 80,  // 饱和下限（允许浅黄）
    .s_max = 255, // 饱和上限（纯黄色）
    .v_min = 100, // 明度下限（允许暗黄）
    .v_max = 255  // 明度上限（最亮黄色）
};
const HSV_Threshold orange_threshold = {
    .h_min = 20,  // 色相下限（覆盖接近纯橙的浅橙）
    .h_max = 28,  // 色相上限（覆盖纯橙，避免偏黄）
    .s_min = 200, // 饱和下限（排除浅橙/粉橙）
    .s_max = 255, // 饱和上限（纯橙色）
    .v_min = 150, // 明度下限（排除暗橙/棕橙）
    .v_max = 255  // 明度上限（最亮橙色）
};
const HSV_Threshold red_threshold = {
    .h_min = 0,   // 色相下限（覆盖纯红）
    .h_max = 15,  // 色相上限（覆盖橘红）
    .s_min = 150, // 饱和下限（允许浅粉）
    .s_max = 255, // 饱和上限（纯红色）
    .v_min = 100, // 明度下限（允许暗红）
    .v_max = 255  // 明度上限（最亮红色）
};
YUV_Threshold green_threshold_yuv = {
    .y_min = 50,  // 最低亮度（暗红）
    .y_max = 200, // 最高亮度（亮红）
    .u_min = 70,  // U分量下限（红色偏品红方向）
    .u_max = 110, // U分量上限（避免进入橙色/黄色区域）
    .v_min = 10,  // V分量下限（红色偏橙红方向）
    .v_max = 130  // V分量上限（避免进入紫色/蓝色区域）
};
bool hsv24_print_pixels_to_file(const Img_t *hsvImg, const char *filename) {
    // -------------------- 输入有效性检查 --------------------
    if (hsvImg == NULL || filename == NULL) {
        fprintf(stderr, "错误：输入参数为空！\n");
        return false;
    }
    if (hsvImg->img == NULL) {
        fprintf(stderr, "错误：图像数据指针为空！\n");
        return false;
    }
    if (hsvImg->width == 0 || hsvImg->height == 0) {
        fprintf(stderr, "错误：图像宽高无效（width=%u, height=%u）！\n",
                hsvImg->width, hsvImg->height);
        return false;
    }
    if (hsvImg->stride < hsvImg->width * 3) {
        fprintf(stderr,
                "错误：行步长不足（stride=%zu，需要至少 %u×3=%zu 字节）！\n",
                hsvImg->stride, hsvImg->width, (size_t)hsvImg->width * 3);
        return false;
    }

    // -------------------- 打开文件 --------------------
    FILE *fp = fopen(filename, "w");
    if (fp == NULL) {
        perror("错误：文件打开失败"); // 输出系统级错误信息（如权限不足）
        return false;
    }

    // -------------------- 遍历图像像素并写入文件 --------------------
    const uint8_t *hsv_data = (const uint8_t *)hsvImg->img; // 转换为字节指针
    size_t bytes_per_pixel = 3; // HSV24每像素3字节（H,S,V）

    for (uint16_t y = 0; y < hsvImg->height; y++) {
        // 计算当前行的起始地址（考虑行步长）
        const uint8_t *row_start = hsv_data + y * hsvImg->stride;

        for (uint16_t x = 0; x < hsvImg->width; x++) {
            // 计算当前像素的起始地址（行内偏移）
            const uint8_t *pixel_start = row_start + x * bytes_per_pixel;

            // 提取H/S/V分量（每个分量占1字节）
            uint8_t h = pixel_start[0];
            uint8_t s = pixel_start[1];
            uint8_t v = pixel_start[2];

            // 格式化写入文件（每行一个像素，H/S/V用空格分隔）
            fprintf(fp, "x:%u y:%u H:%3d S:%3d V:%3d\n", x, y, h, s, v);
        }
    }

    // -------------------- 关闭文件 --------------------
    fclose(fp);
    printf("成功：HSV像素信息已写入 %s（共 %u×%u=%u 个像素）\n", filename,
           hsvImg->width, hsvImg->height,
           (unsigned int)(hsvImg->width * hsvImg->height));
    return true;
}
bool bin8_print_pixels_to_file(const Img_t *hsvImg, const char *filename) {
    // -------------------- 输入有效性检查 --------------------
    if (hsvImg == NULL || filename == NULL) {
        fprintf(stderr, "错误：输入参数为空！\n");
        return false;
    }
    if (hsvImg->img == NULL) {
        fprintf(stderr, "错误：图像数据指针为空！\n");
        return false;
    }
    if (hsvImg->width == 0 || hsvImg->height == 0) {
        fprintf(stderr, "错误：图像宽高无效（width=%u, height=%u）！\n",
                hsvImg->width, hsvImg->height);
        return false;
    }
    if (hsvImg->stride < hsvImg->width) {
        fprintf(stderr,
                "错误：行步长不足（stride=%zu，需要至少 %u×3=%zu 字节）！\n",
                hsvImg->stride, hsvImg->width, (size_t)hsvImg->width * 3);
        return false;
    }

    // -------------------- 打开文件 --------------------
    FILE *fp = fopen(filename, "w");
    if (fp == NULL) {
        perror("错误：文件打开失败"); // 输出系统级错误信息（如权限不足）
        return false;
    }

    // -------------------- 遍历图像像素并写入文件 --------------------
    const uint8_t *hsv_data = (const uint8_t *)hsvImg->img; // 转换为字节指针
    size_t bytes_per_pixel = 1; // HSV24每像素3字节（H,S,V）

    for (uint16_t y = 0; y < hsvImg->height; y++) {
        // 计算当前行的起始地址（考虑行步长）
        const uint8_t *row_start = hsv_data + y * hsvImg->stride;

        for (uint16_t x = 0; x < hsvImg->width; x++) {
            // 计算当前像素的起始地址（行内偏移）
            const uint8_t *pixel_start = row_start + x * bytes_per_pixel;

            // 提取H/S/V分量（每个分量占1字节）
            uint8_t h = pixel_start[0];

            // 格式化写入文件（每行一个像素，H/S/V用空格分隔）
            fprintf(fp, "x:%u y:%u BIN:%3u\n", x, y, h);
        }
    }

    // -------------------- 关闭文件 --------------------
    fclose(fp);
    printf("成功：HSV像素信息已写入 %s（共 %u×%u=%u 个像素）\n", filename,
           hsvImg->width, hsvImg->height,
           (unsigned int)(hsvImg->width * hsvImg->height));
    return true;
}

uint16_t test[256];
img_bool DIP_process(void) {
    memset(test, 0x12, sizeof(test));
    Img_t testImg =
        createAlignedImg(test, 16, 16, 1, IMG_FMT_RGB565, ALIGNMENT);
    Img_t grayImg = createEmptyAlignedImg(testImg.width, testImg.height,
                                          IMG_FMT_GRAY8, ALIGNMENT);
    if (!rgb565_to_gray(&testImg, &grayImg)) {
        return img_false;
    }
    // 打印 test 数组
    printf("rgb array:\n");
    uint16_t *rgb = testImg.img;
    for (uint16_t y = 0; y < testImg.height; y++) {
        for (uint16_t x = 0; x < testImg.width; x++) {
            uint32_t index = y * (testImg.stride / 2) + x;
            printf("%-4x ", rgb[index]);
        }
        printf("\n");
    }
    printf("gray array:\n");
    uint8_t *gray = grayImg.img;
    for (uint16_t y = 0; y < grayImg.height; y++) {
        for (uint16_t x = 0; x < grayImg.width; x++) {
            uint32_t index = y * grayImg.stride + x;
            printf("%-4d ", gray[index]);
        }
        printf("\n");
    }
    img_free(&testImg);
    img_free(&grayImg);
    return img_true;
}
int main(int argc, char *argv[]) {
    // 初始化480x480的LCD模拟器
    if (!LCD_Init(480, 480, "单片机LCD模拟器")) {
        return 1;
    }
    if (!DIP_Init()) {
        return 1;
    }
    // 清屏为白色
    LCD_ClearScreen(WHITE);
    //  绘制文字
    LCD_DrawString(0, 0, "SDL2 LCD Simulator", BLACK, WHITE, FONT_SIZE_16);
    uint8_t scale = 2;
    // 创建rgb图像
    Img_t rgbImg = createAlignedImg((void *)gImage_RCimg2, WIDTH, HEIGHT, 1,
                                    IMG_FMT_RGB565, ALIGNMENT);
    printf("rgbImg info:\n img=%p\n stride=%zu\n width=%d\n height=%d\n",
           rgbImg.img, rgbImg.stride, rgbImg.width, rgbImg.height);
    LCD_DrawImage(rgbImg.img, rgbImg.width, rgbImg.height, 20, 300);

    // rgb图像降采样，2倍
    Img_t downRGB = createAlignedImg((void *)gImage_RCimg2, WIDTH, HEIGHT,
                                     scale, IMG_FMT_RGB565, ALIGNMENT);
    LCD_DrawImage(downRGB.img, downRGB.width, downRGB.height, 20, 20);
    // img_free(&rgbImg);
    // 裁剪downRGB
    Img_t ROIrgbImg =
        creatRoiImg(&downRGB, 0, 0, downRGB.width, downRGB.height, ALIGNMENT);
    printf("ROIrgbImg info:\n img=%p\n stride=%zu\n width=%d\n height=%d\n",
           ROIrgbImg.img, ROIrgbImg.stride, ROIrgbImg.width, ROIrgbImg.height);
    LCD_DrawImage(ROIrgbImg.img, ROIrgbImg.width, ROIrgbImg.height, 20, 120);
    img_free(&downRGB);
    LCD_Refresh();

    // rgb转hsv并根据颜色阈值生成掩码图像
    Img_t hsvImg = createEmptyAlignedImg(ROIrgbImg.width, ROIrgbImg.height,
                                         IMG_FMT_HSV24, ALIGNMENT);
    printf("hsvImg info:\n img=%p\n stride=%zu\n width=%d\n height=%d\n",
           hsvImg.img, hsvImg.stride, hsvImg.width, hsvImg.height);
    rgb565_to_hsv24(&ROIrgbImg, &hsvImg);
    Img_t hsv2binImg = createEmptyAlignedImg(hsvImg.width, hsvImg.height,
                                             IMG_FMT_BIN8, ALIGNMENT);
    printf("hsv2binImg info:\n img=%p\n stride=%zu\n width=%d\n height=%d\n",
           hsv2binImg.img, hsv2binImg.stride, hsv2binImg.width,
           hsv2binImg.height);
    hsv_threshold_segment(&hsvImg, &hsv2binImg, &green_threshold);
    // 形态学去噪
    bin_morph_closing(&hsv2binImg, 3);
    bin_morph_opening(&hsv2binImg, 3);
    LCD_DrawBinaryImage_8Bit(hsv2binImg.img, hsv2binImg.width,
                             hsv2binImg.height, 20, 220);
    LCD_Refresh();
    BlockInfo_t *blocks =
        malloc(sizeof(BlockInfo_t) * hsv2binImg.width * hsv2binImg.height);
    // BlockInfo_t blocks[hsv2binImg.width * hsv2binImg.height];
    uint16_t num_blocks = img_find_connected_components(&hsv2binImg, blocks, 1);

    // // rgb转yuv并根据颜色阈值生成掩码图像
    // Img_t yuvImg = createEmptyAlignedImg(ROIrgbImg.width, ROIrgbImg.height,
    //                                      IMG_FMT_YUYV, ALIGNMENT);
    // rgb565_to_yuv422(&ROIrgbImg, &yuvImg);
    // Img_t yuv2binImg = createEmptyAlignedImg(yuvImg.width, yuvImg.height,
    //                                          IMG_FMT_BIN8, ALIGNMENT);
    // yuv_threshold_segment(&yuvImg, &yuv2binImg, &green_threshold_yuv);
    // bin_morph_closing(&yuv2binImg, 3);
    // bin_morph_opening(&yuv2binImg, 3);
    // LCD_DrawBinaryImage_8Bit(yuv2binImg.img, yuv2binImg.width,
    //                          yuv2binImg.height, 20, 220);
    // LCD_Refresh();
    // BlockInfo_t blocks[yuv2binImg.width * yuv2binImg.height];
    // uint16_t num_blocks = img_find_connected_components(&yuv2binImg, blocks,
    // 1);

    // 输出结果
    printf("检测到 %d 个色块:\n", num_blocks);
    for (uint16_t i = 0; i < num_blocks; i++) {
        BlockInfo_t *block = &blocks[i];
        uint16_t bbox_width = block->max_x - block->min_x + 1;
        uint16_t bbox_height = block->max_y - block->min_y + 1;

        printf("色块id %d:\n", block->id);
        printf("  面积: %d 像素\n", block->area);
        printf("  中心点: (%d, %d)\n", block->centroid_x, block->centroid_y);
        printf("  边界框: 位置(%d, %d), 尺寸(%d x %d)\n", block->min_x,
               block->min_y, bbox_width, bbox_height);
        printf("\n");
        LCD_DrawRect(block->min_x + 20, block->min_y + 220, bbox_width,
                     bbox_height, RED);
    }
    LCD_Refresh();

    // BlockInfo_t blockTest =
    //     restoreOneBlockInfo(&blocks[0], 2, WIDTH, HEIGHT, img_true);
    BlockInfo_t blockTset[num_blocks];
    restoreBlocksInfo(blocks, num_blocks, 2, WIDTH, HEIGHT, blockTset,
                      img_true);
    // 输出结果
    printf("检测到 %d 个色块:\n", num_blocks);
    for (uint16_t i = 0; i < num_blocks; i++) {
        BlockInfo_t *block = &blockTset[i];
        uint16_t bbox_width = block->max_x - block->min_x + 1;
        uint16_t bbox_height = block->max_y - block->min_y + 1;

        printf("色块id %d:\n", block->id);
        printf("  面积: %d 像素\n", block->area);
        printf("  中心点: (%d, %d)\n", block->centroid_x, block->centroid_y);
        printf("  边界框: 位置(%d, %d), 尺寸(%d x %d)\n", block->min_x,
               block->min_y, bbox_width, bbox_height);
        printf("\n");
        LCD_DrawRect(block->min_x + 20, block->min_y + 300, bbox_width,
                     bbox_height, RED);
    }
    LCD_Refresh();

    // DIP_process();

    // 事件循环
    LCD_Event event;
    bool running = true;
    printf("press \"ESC\" to exit is app\n");
    while (running) {
        while (LCD_PollEvent(&event)) {
            if (event.type == LCD_EVENT_QUIT ||
                (event.type == LCD_EVENT_KEY && event.key == SDLK_ESCAPE)) {
                running = false;
            } else if (event.type == LCD_EVENT_TOUCH) {
                printf("touch: x:%d, y:%d ", event.touch.x, event.touch.y);
                uint16_t rgb =
                    LCD_GetFreambuffer_value(event.touch.x, event.touch.y);
                uint8_t r0_8 = util_rgb_convert_5_to_8((rgb >> 11) & 0x1F);
                uint8_t g0_8 = util_rgb_convert_6_to_8((rgb >> 5) & 0x3F);
                uint8_t b0_8 = util_rgb_convert_5_to_8(rgb & 0x1F);
                printf(" rgb:0x%02X r:%u g:%u b:%u\n", rgb, r0_8, g0_8, b0_8);
            }
        }
        SDL_Delay(10);
    }

    // 清理资源
    LCD_Deinit();
    // 释放灰度图像
    // img_free(&grayImg);
    return 0;
}