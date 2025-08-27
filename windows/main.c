#include "DIP.h"
#include "RC16bitgrayImg.h"
#include "RCbinaryImg.h"
#include "RCimg.h"
#include "img.h"
#include "lcd_simulator.h"
#include <stdio.h>

#define WIDTH 320
#define HEIGHT 176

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

    // 图像处理
    Img_t rgbImg = createAlignedImg((void *)gImage_RCimg, WIDTH, HEIGHT,
                                    IMG_FMT_RGB565, ALIGNMENT);

    printf("rgbImg info:\n img=%p\n stride=%d\n width=%d\n height=%d\n",
           rgbImg.img, rgbImg.stride, rgbImg.width, rgbImg.height);
    LCD_DrawImage((uint16_t *)rgbImg.img, WIDTH, HEIGHT, 20, 20);
    LCD_Refresh();
    // Img_t grayImg =
    //     createEmptyAlignedImg(WIDTH, HEIGHT, IMG_FMT_GRAY8, ALIGNMENT);
    // rgb565_to_gray(&rgbImg, &grayImg);
    // // 释放rgb图像
    // printf("grayImg info:\n img=%p\n stride=%d\n width=%d\n height=%d\n",
    //        grayImg.img, grayImg.stride, grayImg.width, grayImg.height);

    // LCD_DrawGrayscaleImage((uint8_t *)grayImg.img, grayImg.width,
    //                        grayImg.height, 40, 40);
    // Img_t binImg = createEmptyAlignedImg(WIDTH, HEIGHT, IMG_FMT_BIN,
    // ALIGNMENT); gray_to_bin(&grayImg, &binImg, 64, IMG_NOINVERT);
    // LCD_DrawBinaryImageStride_8Bit(binImg.img, binImg.width - 160,
    //                                binImg.height - 80, binImg.stride, 20,
    //                                300);
    // LCD_Refresh();

    Img_t yuv422Img =
        createEmptyAlignedImg(WIDTH, HEIGHT, IMG_FMT_YUYV, ALIGNMENT);
    printf("yuv422Img info:\n img=%p\n stride=%d\n width=%d\n height=%d\n",
           yuv422Img.img, yuv422Img.stride, yuv422Img.width, yuv422Img.height);
    rgb565_to_yuv422(&rgbImg, &yuv422Img);
    Img_t yuv2grayImg =
        createEmptyAlignedImg(WIDTH, HEIGHT, IMG_FMT_GRAY8, ALIGNMENT);
    printf("yuv2grayImg info:\n img=%p\n stride=%d\n width=%d\n height=%d\n",
           yuv2grayImg.img, yuv2grayImg.stride, yuv2grayImg.width,
           yuv2grayImg.height);
    yuv422_to_gray(&yuv422Img, &yuv2grayImg);
    LCD_DrawGrayscaleImage(yuv2grayImg.img, WIDTH, HEIGHT, 20, 300);
    LCD_Refresh();
    // 事件循环
    LCD_Event event;
    bool running = true;
    printf("press \"ESC\" to exit is app");
    while (running) {
        while (LCD_PollEvent(&event)) {
            if (event.type == LCD_EVENT_QUIT ||
                (event.type == LCD_EVENT_KEY && event.key == SDLK_ESCAPE)) {
                running = false;
            } else if (event.type == LCD_EVENT_TOUCH) {
                printf("touch: x:%d, y:%d\n", event.touch.x, event.touch.y);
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