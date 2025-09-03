#include "DIP.h"
#include "DIP_algorithms.h"
#include "DIP_utils.h"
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

    printf("rgbImg info:\n img=%p\n stride=%zu\n width=%d\n height=%d\n",
           rgbImg.img, rgbImg.stride, rgbImg.width, rgbImg.height);
    LCD_DrawImage(rgbImg.img, rgbImg.width, rgbImg.height, 20, 20);
    LCD_Refresh();
    // Img_t yuvImg =
    //     createEmptyAlignedImg(WIDTH, HEIGHT, IMG_FMT_YUYV, ALIGNMENT);
    // rgb565_to_yuv422(&rgbImg, &yuvImg);
    // Img_t rgbImg2 =
    //     createEmptyAlignedImg(WIDTH, HEIGHT, IMG_FMT_RGB565, ALIGNMENT);
    // yuv422_to_rgb565(&yuvImg, &rgbImg2);
    // LCD_DrawImage(rgbImg2.img, rgbImg2.width, rgbImg2.height, 20, 300);
    // LCD_Refresh();

    Img_t grayImg =
        createEmptyAlignedImg(WIDTH, HEIGHT, IMG_FMT_GRAY8, ALIGNMENT);
    rgb565_to_gray(&rgbImg, &grayImg);
    // 释放rgb图像
    img_free(&rgbImg);
    printf("grayImg info:\n img=%p\n stride=%d\n width=%d\n height=%d\n",
           grayImg.img, grayImg.stride, grayImg.width, grayImg.height);
    addSaltPepperNoise(&grayImg, 0.01, 0.01);
    LCD_DrawGrayscaleImageStride(grayImg.img, grayImg.width, grayImg.height,
                                 grayImg.stride, 40, 40);
    LCD_Refresh();
    // Img_t grayImg2 =
    //     createEmptyAlignedImg(WIDTH, HEIGHT, IMG_FMT_GRAY8, ALIGNMENT);
    // img_memcpy(&grayImg2, &grayImg, 0);
    Img_t grayImg2 =
        creatRoiImg(&grayImg, 0, 0, WIDTH / 2, HEIGHT / 2, ALIGNMENT);
    // medianFilter(&grayImg2);
    medianFilter_Fast(&grayImg2);
    LCD_DrawGrayscaleImageStride(grayImg2.img, grayImg2.width, grayImg2.height,
                                 grayImg2.stride, 40, 200);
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