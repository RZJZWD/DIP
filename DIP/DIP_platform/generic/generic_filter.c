#include "DIP_algorithms.h"
#include "DIP_utils.h"
#include <stdlib.h>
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
        }
        gray += grayImg->stride;
    }
    return img_true;
}
img_bool G_medianFilter(Img_t *grayImg) {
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
img_bool G_medianFilter_Fast(Img_t *grayImg);