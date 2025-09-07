/**
 * @file lcd_simulator.c
 * @brief SDL2实现的LCD模拟器实现
 */

#include "lcd_simulator.h"
#include "font.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// 全局变量
static SDL_Window *g_window = NULL;
static SDL_Renderer *g_renderer = NULL;
static SDL_Texture *g_texture = NULL;
static uint16_t *g_framebuffer = NULL;
static int g_width = 0;
static int g_height = 0;

uint16_t LCD_GetFreambuffer_value(uint16_t x, uint16_t y) {
    return g_framebuffer[x + y * g_width];
}
bool LCD_Init(int width, int height, const char *title) {
    if (SDL_Init(SDL_INIT_VIDEO)) {
        fprintf(stderr, "SDL初始化失败: %s\n", SDL_GetError());
        return false;
    }

    g_width = width;
    g_height = height;

    // 创建窗口
    g_window = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED,
                                SDL_WINDOWPOS_CENTERED, width, height, 0);
    if (!g_window) {
        fprintf(stderr, "窗口创建失败: %s\n", SDL_GetError());
        return false;
    }

    // 创建渲染器
    g_renderer = SDL_CreateRenderer(g_window, -1, 0);
    if (!g_renderer) {
        fprintf(stderr, "渲染器创建失败: %s\n", SDL_GetError());
        return false;
    }

    // 创建纹理 (RGB565格式)
    g_texture = SDL_CreateTexture(g_renderer, SDL_PIXELFORMAT_RGB565,
                                  SDL_TEXTUREACCESS_STREAMING, width, height);
    if (!g_texture) {
        fprintf(stderr, "纹理创建失败: %s\n", SDL_GetError());
        return false;
    }

    // 分配帧缓冲区
    g_framebuffer = (uint16_t *)malloc(width * height * sizeof(uint16_t));
    if (!g_framebuffer) {
        fprintf(stderr, "帧缓冲区分配失败\n");
        return false;
    }

    // 初始清屏
    LCD_ClearScreen(BLACK);
    LCD_Refresh();

    return true;
}

void LCD_Deinit(void) {
    if (g_texture)
        SDL_DestroyTexture(g_texture);
    if (g_renderer)
        SDL_DestroyRenderer(g_renderer);
    if (g_window)
        SDL_DestroyWindow(g_window);
    if (g_framebuffer)
        free(g_framebuffer);

    SDL_Quit();
}

void LCD_DrawPixel(int x, int y, uint16_t color) {
    if (x >= 0 && x < g_width && y >= 0 && y < g_height) {
        g_framebuffer[y * g_width + x] = color;
    }
}

void LCD_FillRect(int x, int y, int w, int h, uint16_t color) {
    // 裁剪矩形区域到屏幕范围内
    if (x < 0) {
        w += x;
        x = 0;
    }
    if (y < 0) {
        h += y;
        y = 0;
    }
    if (x + w > g_width)
        w = g_width - x;
    if (y + h > g_height)
        h = g_height - y;

    if (w <= 0 || h <= 0)
        return;

    for (int row = y; row < y + h; row++) {
        for (int col = x; col < x + w; col++) {
            g_framebuffer[row * g_width + col] = color;
        }
    }
}

void LCD_ClearScreen(uint16_t color) {
    for (int i = 0; i < g_width * g_height; i++) {
        g_framebuffer[i] = color;
    }
}

void LCD_Refresh(void) {
    SDL_UpdateTexture(g_texture, NULL, g_framebuffer,
                      g_width * sizeof(uint16_t));
    SDL_RenderClear(g_renderer);
    SDL_RenderCopy(g_renderer, g_texture, NULL, NULL);
    SDL_RenderPresent(g_renderer);
}

void LCD_DrawChar(int x, int y, char c, uint16_t color, uint16_t bg_color,
                  int font_size) {
    int char_width = (font_size == FONT_SIZE_12) ? 6 : 8;
    int char_height = (font_size == FONT_SIZE_12) ? 12 : 16;
    int char_index = c - 32; // ASCII可打印字符从32开始

    if (char_index < 0 || char_index > 94)
        return; // 只支持可打印ASCII字符

    // 创建临时缓冲区存储字符图像
    uint16_t *char_buffer =
        (uint16_t *)malloc(char_width * char_height * sizeof(uint16_t));
    if (!char_buffer)
        return;

    // 初始化缓冲区为背景色
    for (int i = 0; i < char_width * char_height; i++) {
        char_buffer[i] = bg_color;
    }

    for (int row = 0; row < char_height; row++) {
        uint8_t line = 0;

        // 获取字模数据
        if (font_size == FONT_SIZE_12) {
            line = font12[char_index][row];
        } else {
            line = font16[char_index][row];
        }

        // 绘制字符的每一行
        for (int col = 0; col < char_width; col++) {
            if (line & (0x80 >> col)) { // 检查位是否为1
                char_buffer[row * char_width + col] = color;
            }
        }
    }

    // 一次性绘制整个字符
    for (int row = 0; row < char_height; row++) {
        for (int col = 0; col < char_width; col++) {
            int px = x + col;
            int py = y + row;
            if (bg_color != TRANSPARENT ||
                char_buffer[row * char_width + col] != bg_color) {
                LCD_DrawPixel(px, py, char_buffer[row * char_width + col]);
            }
        }
    }

    free(char_buffer);
}

void LCD_DrawString(int x, int y, const char *str, uint16_t color,
                    uint16_t bg_color, int font_size) {
    int char_width = (font_size == FONT_SIZE_12) ? 6 : 8;
    int orig_x = x;

    while (*str) {
        if (*str == '\n') {
            y += font_size;
            x = orig_x;
        } else {
            LCD_DrawChar(x, y, *str, color, bg_color, font_size);
            x += char_width;
        }
        str++;
    }
}

void LCD_DrawImage(const uint16_t *img_data, int img_width, int img_height,
                   int x, int y) {
    LCD_DrawImageStride(img_data, img_width, img_height, 0, x, y);
}
void LCD_DrawImageStride(const uint16_t *img_data, int img_width,
                         int img_height, int img_stride, int x, int y) {
    if (img_stride == 0) {
        img_stride = img_width;
    }
    img_stride = img_stride;
    // 计算图像在帧缓冲区中的位置
    int start_x = (x < 0) ? 0 : x;
    int start_y = (y < 0) ? 0 : y;
    int end_x = (x + img_width > g_width) ? g_width : x + img_width;
    int end_y = (y + img_height > g_height) ? g_height : y + img_height;

    // 绘制图像
    for (int row = start_y; row < end_y; row++) {
        for (int col = start_x; col < end_x; col++) {
            int img_x = col - x;
            int img_y = row - y;

            if (img_x >= 0 && img_x < img_width && img_y >= 0 &&
                img_y < img_height) {
                uint16_t pixel = img_data[img_y * img_stride + img_x];
                LCD_DrawPixel(col, row, pixel);
            }
        }
    }
}
bool LCD_PollEvent(LCD_Event *event) {
    SDL_Event sdl_event;
    if (SDL_PollEvent(&sdl_event)) {
        switch (sdl_event.type) {
        case SDL_QUIT:
            event->type = LCD_EVENT_QUIT;
            return true;

        case SDL_KEYDOWN:
            event->type = LCD_EVENT_KEY;
            event->key = sdl_event.key.keysym.sym;
            return true;

        case SDL_MOUSEBUTTONDOWN:
            event->type = LCD_EVENT_TOUCH;
            event->touch.x = sdl_event.button.x;
            event->touch.y = sdl_event.button.y;
            return true;
        }
    }
    return false;
}
// ==================== 新增功能 ====================

// 修改后的LCD_DrawGrayscaleImage函数
void LCD_DrawGrayscaleImage(const uint8_t *img_data, int img_width,
                            int img_height, int x, int y) {
    LCD_DrawGrayscaleImageStride(img_data, img_width, img_height, 0, x, y);
}
void LCD_DrawGrayscaleImageStride(const uint8_t *img_data, int img_width,
                                  int img_height, int img_stride, int x,
                                  int y) {
    if (img_stride == 0) {
        img_stride = img_width;
    }
    // 计算屏幕上的可见区域
    int screen_start_x = (x < 0) ? 0 : x;
    int screen_start_y = (y < 0) ? 0 : y;
    int screen_end_x = (x + img_width > g_width) ? g_width : x + img_width;
    int screen_end_y = (y + img_height > g_height) ? g_height : y + img_height;

    // 计算图像中的对应区域
    int img_start_x = (x < 0) ? -x : 0;
    int img_start_y = (y < 0) ? -y : 0;

    // 只绘制可见部分
    for (int screen_y = screen_start_y, img_y = img_start_y;
         screen_y < screen_end_y; screen_y++, img_y++) {

        for (int screen_x = screen_start_x, img_x = img_start_x;
             screen_x < screen_end_x; screen_x++, img_x++) {

            // 确保不超出图像边界
            if (img_x < img_width && img_y < img_height) {
                // uint8_t gray = img_data[img_y * img_width + img_x];
                uint8_t gray = img_data[img_y * img_stride + img_x];
                // 将灰度值转换为RGB565格式
                uint16_t r = (gray >> 3) & 0x1F;
                uint16_t g = (gray >> 2) & 0x3F;
                uint16_t b = (gray >> 3) & 0x1F;
                uint16_t color = (r << 11) | (g << 5) | b;

                LCD_DrawPixel(screen_x, screen_y, color);
            }
        }
    }
}
void LCD_DrawBinaryImage(const uint8_t *img_data, int img_width, int img_height,
                         int x, int y, bool invert) {
    LCD_DrawBinaryImageStride(img_data, img_width, img_height, 0, x, y, invert);
}
void LCD_DrawBinaryImageStride(const uint8_t *img_data, int img_width,
                               int img_height, int img_stride, int x, int y,
                               bool invert) {
    // 如果步长为0，则计算默认步长
    if (img_stride <= 0) {
        img_stride = (img_width + 7) / 8;
    }

    // 计算图像在屏幕中的有效显示区域（防止越界）
    int start_x = (x < 0) ? 0 : x;
    int start_y = (y < 0) ? 0 : y;
    int end_x = (x + img_width > g_width) ? g_width : x + img_width;
    int end_y = (y + img_height > g_height) ? g_height : y + img_height;

    // 遍历屏幕有效区域内的每个像素
    for (int row = start_y; row < end_y; row++) {
        for (int col = start_x; col < end_x; col++) {
            // 计算当前像素在原始图像数据中的坐标
            int img_x = col - x;
            int img_y = row - y;

            // 仅处理原始图像范围内的像素
            if (img_x >= 0 && img_x < img_width && img_y >= 0 &&
                img_y < img_height) {
                // 计算字节索引（行优先）和位索引（最高位对应最左像素）
                int byte_index = img_y * img_stride + (img_x / 8);
                int bit_index = 7 - (img_x % 8); // 0对应最左像素，7对应最右像素

                // 从字节中提取当前像素的位值（0或1）
                uint8_t byte = img_data[byte_index];
                uint8_t bit = (byte >> bit_index) & 0x01;

                // 根据反相标志位决定颜色
                uint16_t color;
                if (invert) {
                    // 反相模式：位为1显示黑色，位为0显示白色
                    color = bit ? 0x0000 : 0xFFFF;
                } else {
                    // 正常模式：位为1显示白色，位为0显示黑色
                    color = bit ? 0xFFFF : 0x0000;
                }

                // 在LCD上绘制该像素
                LCD_DrawPixel(col, row, color);
            }
        }
    }
}
void LCD_DrawBinaryImage_color(const uint8_t *img_data, int img_width,
                               int img_height, int x, int y, uint16_t fg_color,
                               uint16_t bg_color) {
    LCD_DrawBinaryImageStride_color(img_data, img_width, img_height, 0, x, y,
                                    fg_color, bg_color);
}
void LCD_DrawBinaryImageStride_color(const uint8_t *img_data, int img_width,
                                     int img_height, int img_stride, int x,
                                     int y, uint16_t fg_color,
                                     uint16_t bg_color) {
    // 如果步长为0，则计算默认步长
    if (img_stride <= 0) {
        img_stride = (img_width + 7) / 8;
    }

    // 计算图像在帧缓冲区中的位置
    int start_x = (x < 0) ? 0 : x;
    int start_y = (y < 0) ? 0 : y;
    int end_x = (x + img_width > g_width) ? g_width : x + img_width;
    int end_y = (y + img_height > g_height) ? g_height : y + img_height;

    // 绘制图像
    for (int row = start_y; row < end_y; row++) {
        for (int col = start_x; col < end_x; col++) {
            int img_x = col - x;
            int img_y = row - y;

            if (img_x >= 0 && img_x < img_width && img_y >= 0 &&
                img_y < img_height) {
                // 计算字节索引和位索引
                int byte_index = img_y * img_stride + img_x / 8;
                int bit_index = 7 - (img_x % 8); // 0对应最左，7对应最右

                // 获取位值
                uint8_t byte = img_data[byte_index];
                uint8_t bit = (byte >> bit_index) & 0x01;

                // 根据位值选择颜色
                uint16_t color = bit ? fg_color : bg_color;
                LCD_DrawPixel(col, row, color);
            }
        }
    }
}
void LCD_DrawBinaryImage_8Bit(const uint8_t *img_data, int img_width,
                              int img_height, int x, int y) {
    LCD_DrawBinaryImageStride_8Bit(img_data, img_width, img_height, 0, x, y);
}
void LCD_DrawBinaryImageStride_8Bit(const uint8_t *img_data, int img_width,
                                    int img_height, int img_stride, int x,
                                    int y) {
    // 如果步长为0，则计算默认步长
    if (img_stride <= 0) {
        img_stride = img_width;
    }
    // 计算图像在屏幕中的有效显示区域（防止越界）
    int start_x = (x < 0) ? 0 : x;
    int start_y = (y < 0) ? 0 : y;
    int end_x = (x + img_width > g_width) ? g_width : x + img_width;
    int end_y = (y + img_height > g_height) ? g_height : y + img_height;

    // 遍历屏幕有效区域内的每个像素
    for (int row = start_y; row < end_y; row++) {
        for (int col = start_x; col < end_x; col++) {
            // 计算当前像素在原始图像数据中的坐标
            int img_x = col - x;
            int img_y = row - y;

            // 仅处理原始图像范围内的像素
            if (img_x >= 0 && img_x < img_width && img_y >= 0 &&
                img_y < img_height) {
                // 读取8位二值图像的单个像素值（0-255）
                uint8_t pixel_value = img_data[img_y * img_stride + img_x];

                // 直接根据像素值判断颜色：0xFF（255）为白色，其他为黑色
                uint16_t color = (pixel_value == 0xFF) ? 0xFFFF : 0x0000;

                // 在LCD上绘制该像素
                LCD_DrawPixel(col, row, color);
            }
        }
    }
}
// ==================== 新增绘图函数实现 ====================

void LCD_DrawLine(int x0, int y0, int x1, int y1, uint16_t color) {
    int dx = abs(x1 - x0);
    int dy = abs(y1 - y0);
    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx - dy;
    int e2;

    while (1) {
        LCD_DrawPixel(x0, y0, color);
        if (x0 == x1 && y0 == y1)
            break;
        e2 = 2 * err;
        if (e2 > -dy) {
            err -= dy;
            x0 += sx;
        }
        if (e2 < dx) {
            err += dx;
            y0 += sy;
        }
    }
}

void LCD_DrawRect(int x, int y, int w, int h, uint16_t color) {
    // 绘制上边
    LCD_DrawLine(x, y, x + w - 1, y, color);
    // 绘制下边
    LCD_DrawLine(x, y + h - 1, x + w - 1, y + h - 1, color);
    // 绘制左边
    LCD_DrawLine(x, y, x, y + h - 1, color);
    // 绘制右边
    LCD_DrawLine(x + w - 1, y, x + w - 1, y + h - 1, color);
}

void LCD_DrawCircle(int x0, int y0, int r, uint16_t color) {
    int x = r;
    int y = 0;
    int err = 0;

    while (x >= y) {
        LCD_DrawPixel(x0 + x, y0 + y, color);
        LCD_DrawPixel(x0 + y, y0 + x, color);
        LCD_DrawPixel(x0 - y, y0 + x, color);
        LCD_DrawPixel(x0 - x, y0 + y, color);
        LCD_DrawPixel(x0 - x, y0 - y, color);
        LCD_DrawPixel(x0 - y, y0 - x, color);
        LCD_DrawPixel(x0 + y, y0 - x, color);
        LCD_DrawPixel(x0 + x, y0 - y, color);

        if (err <= 0) {
            y += 1;
            err += 2 * y + 1;
        }
        if (err > 0) {
            x -= 1;
            err -= 2 * x + 1;
        }
    }
}

void LCD_FillCircle(int x0, int y0, int r, uint16_t color) {
    int x = r;
    int y = 0;
    int err = 0;

    while (x >= y) {
        // 绘制水平线填充圆
        LCD_DrawLine(x0 - x, y0 + y, x0 + x, y0 + y, color);
        LCD_DrawLine(x0 - x, y0 - y, x0 + x, y0 - y, color);
        LCD_DrawLine(x0 - y, y0 + x, x0 + y, y0 + x, color);
        LCD_DrawLine(x0 - y, y0 - x, x0 + y, y0 - x, color);

        if (err <= 0) {
            y += 1;
            err += 2 * y + 1;
        }
        if (err > 0) {
            x -= 1;
            err -= 2 * x + 1;
        }
    }
}
void LCD_DrawRectByPoints(int x0, int y0, int x1, int y1, int x2, int y2,
                          int x3, int y3, uint16_t color) {
    // 连接四个点形成矩形
    LCD_DrawLine(x0, y0, x1, y1, color); // 点1到点2
    LCD_DrawLine(x1, y1, x2, y2, color); // 点2到点3
    LCD_DrawLine(x2, y2, x3, y3, color); // 点3到点4
    LCD_DrawLine(x3, y3, x0, y0, color); // 点4到点1
}