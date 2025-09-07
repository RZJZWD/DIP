/**
 * @file lcd_simulator.h
 * @brief SDL2实现的LCD模拟器，兼容单片机LCD操作方式
 *
 * 提供类似单片机LCD的API接口，支持像素操作、字体显示和图像渲染
 * 包含12号和16号点阵字库，支持ASCII字符显示
 */

#ifndef LCD_SIMULATOR_H
#define LCD_SIMULATOR_H

#include "include/SDL.h"
#include "include/SDL_main.h"
#include <stdbool.h>
#include <stdint.h>

// 常用颜色定义 (RGB565格式)
#define WHITE 0xFFFF       // 白色
#define BLACK 0x0000       // 黑色
#define BLUE 0x001F        // 蓝色
#define BRED 0XF81F        // 棕红色
#define GRED 0XFFE0        // 绿红色
#define GBLUE 0X07FF       // 绿蓝色
#define RED 0xF800         // 红色
#define MAGENTA 0xF81F     // 品红色
#define GREEN 0x07E0       // 绿色
#define CYAN 0x7FFF        // 青色
#define YELLOW 0xFFE0      // 黄色
#define BROWN 0XBC40       // 棕色
#define BRRED 0XFC07       // 棕红色
#define GRAY 0X8430        // 灰色
#define DARKBLUE 0X01CF    // 深蓝色
#define LIGHTBLUE 0X7D7C   // 浅蓝色
#define GRAYBLUE 0X5458    // 灰蓝色
#define TRANSPARENT 0x1234 // 添加透明色定义（任意不常用的值）

// 字体大小定义
#define FONT_SIZE_12 12
#define FONT_SIZE_16 16

// LCD事件类型
typedef enum {
    LCD_EVENT_NONE,  // 无事件
    LCD_EVENT_KEY,   // 按键事件
    LCD_EVENT_TOUCH, // 触摸事件
    LCD_EVENT_QUIT   // 退出事件
} LCD_EventType;

// LCD事件结构
typedef struct {
    LCD_EventType type; // 事件类型
    union {
        SDL_Keycode key; // 按键值 (SDL_Keycode)
        struct {
            int x; // 触摸X坐标
            int y; // 触摸Y坐标
        } touch;
    };
} LCD_Event;
uint16_t LCD_GetFreambuffer_value(uint16_t x, uint16_t y);
/**
 * @brief 初始化LCD模拟器
 *
 * @param width LCD宽度(像素)
 * @param height LCD高度(像素)
 * @param title 窗口标题
 * @return true 初始化成功
 * @return false 初始化失败
 */
bool LCD_Init(int width, int height, const char *title);

/**
 * @brief 关闭LCD模拟器并释放资源
 */
void LCD_Deinit(void);

/**
 * @brief 绘制单个像素点
 *
 * @param x X坐标
 * @param y Y坐标
 * @param color 颜色值 (RGB565)
 */
void LCD_DrawPixel(int x, int y, uint16_t color);

/**
 * @brief 填充矩形区域
 *
 * @param x 起始X坐标
 * @param y 起始Y坐标
 * @param w 宽度
 * @param h 高度
 * @param color 填充颜色 (RGB565)
 */
void LCD_FillRect(int x, int y, int w, int h, uint16_t color);

/**
 * @brief 清屏
 *
 * @param color 背景颜色 (RGB565)
 */
void LCD_ClearScreen(uint16_t color);

/**
 * @brief 刷新显示 (将内存帧缓冲区内容渲染到屏幕)
 */
void LCD_Refresh(void);

/**
 * @brief 绘制单个字符
 *
 * @param x 起始X坐标
 * @param y 起始Y坐标
 * @param c 要绘制的字符
 * @param color 字符颜色 (RGB565)
 * @param bg_color 背景颜色 (RGB565)
 * @param font_size 字体大小 (FONT_SIZE_12 或 FONT_SIZE_16)
 */
void LCD_DrawChar(int x, int y, char c, uint16_t color, uint16_t bg_color,
                  int font_size);

/**
 * @brief 绘制字符串
 *
 * @param x 起始X坐标
 * @param y 起始Y坐标
 * @param str 要绘制的字符串
 * @param color 字符颜色 (RGB565)
 * @param bg_color 背景颜色 (RGB565)
 * @param font_size 字体大小 (FONT_SIZE_12 或 FONT_SIZE_16)
 */
void LCD_DrawString(int x, int y, const char *str, uint16_t color,
                    uint16_t bg_color, int font_size);

/**
 * @brief 加载图像数据到LCD(RGB565格式)，宽高严格等于实际图像宽高
 * @param img_data 图像数据指针
 * @param img_width 图像宽度
 * @param img_height 图像高度
 * @param x 绘制位置X坐标
 * @param y 绘制位置Y坐标
 */
void LCD_DrawImage(const uint16_t *img_data, int img_width, int img_height,
                   int x, int y);
/**
 * @brief 加载带步长图像数据到LCD(RGB565格式)
 * @param img_data 图像数据指针
 * @param img_width 图像宽度
 * @param img_height 图像高度
 * @param img_stride 图像步长，为0则不使用步长
 * @param x 绘制位置X坐标
 * @param y 绘制位置Y坐标
 */
void LCD_DrawImageStride(const uint16_t *img_data, int img_width,
                         int img_height, int img_stride, int x, int y);
/**
 * @brief 轮询LCD事件
 *
 * @param event 事件结构体指针
 * @return true 有事件发生
 * @return false 无事件
 */
bool LCD_PollEvent(LCD_Event *event);

/**
 * @brief 绘制灰度图像 (8位/像素，0=黑，255=白) 宽高严格等于实际图像宽高
 * @param img_data 灰度图像数据指针 (每个像素1字节)
 * @param img_width 图像宽度
 * @param img_height 图像高度
 * @param x 绘制位置X坐标
 * @param y 绘制位置Y坐标
 */
void LCD_DrawGrayscaleImage(const uint8_t *img_data, int img_width,
                            int img_height, int x, int y);
/**
 * @brief 绘制带步长的灰度图像 (8位/像素，0=黑，255=白)
 * @param img_data 图像数据指针
 * @param img_width 图像宽度
 * @param img_height 图像高度
 * @param img_stride 图像步长，为0则不使用步长
 * @param x 绘制位置X坐标
 * @param y 绘制位置Y坐标
 */
void LCD_DrawGrayscaleImageStride(const uint8_t *img_data, int img_width,
                                  int img_height, int img_stride, int x, int y);
/**
 * @brief 绘制二值图像 (1位/像素)，宽高严格等于实际图像宽高
 * @param img_data 二值图像数据指针
 * (每个字节存储8个像素，按行排列，MSB对应最左像素)
 * @param img_width 图像宽度
 * @param img_height 图像高度
 * @param x 绘制位置X坐标
 * @param y 绘制位置Y坐标
 * @param invert true反相，false不反相
 */
void LCD_DrawBinaryImage(const uint8_t *img_data, int img_width, int img_height,
                         int x, int y, bool invert);
/**
 * @brief 绘制带步长的二值图像 (1位/像素)
 * @param img_data 二值图像数据指针
 * (每个字节存储8个像素，按行排列，MSB对应最左像素)
 * @param img_width 图像宽度
 * @param img_height 图像高度
 * @param img_stride 图像步长,一般为图像实际宽度/8，为0则不使用步长
 * @param x 绘制位置X坐标
 * @param y 绘制位置Y坐标
 * @param invert true反相，false不反相
 */
void LCD_DrawBinaryImageStride(const uint8_t *img_data, int img_width,
                               int img_height, int img_stride, int x, int y,
                               bool invert);
/**
 * @brief 绘制指定两种颜色的二值图像 (1位/像素)，宽高严格等于实际图像宽高
 * @param img_data 二值图像数据指针
 * (每个字节存储8个像素，按行排列，MSB对应最左像素)
 * @param img_width 图像宽度
 * @param img_height 图像高度
 * @param x 绘制位置X坐标
 * @param y 绘制位置Y坐标
 * @param fg_color: 前景色(1的像素颜色)
 * @param bg_color: 背景色(0的像素颜色)
 */
void LCD_DrawBinaryImage_color(const uint8_t *img_data, int img_width,
                               int img_height, int x, int y, uint16_t fg_color,
                               uint16_t bg_color);
/**
 * @brief 绘制指定两种颜色的带步长的二值图像 (1位/像素)
 *
 * @param img_data 二值图像数据指针
 * (每个字节存储8个像素，按行排列，MSB对应最左像素)
 * @param img_width 图像宽度
 * @param img_height 图像高度
 * @param img_stride 图像步长,一般为图像实际宽度/8，为0则不使用步长
 * @param x 绘制位置X坐标
 * @param y 绘制位置Y坐标
 * @param fg_color: 前景色(1的像素颜色)
 * @param bg_color: 背景色(0的像素颜色)
 */
void LCD_DrawBinaryImageStride_color(const uint8_t *img_data, int img_width,
                                     int img_height, int img_stride, int x,
                                     int y, uint16_t fg_color,
                                     uint16_t bg_color);
/**
 * @brief 绘制二值图像(8位/像素)，宽高严格等于实际图像宽高
 * @param img_data: 图像数据指针(每个字节8个像素，高位在左)
 * @param img_width: 图像实际宽度(像素)
 * @param img_height: 图像高度(像素)
 * @param x: 屏幕起始X坐标
 * @param y: 屏幕起始Y坐标
 */
void LCD_DrawBinaryImage_8Bit(const uint8_t *img_data, int img_width,
                              int img_height, int x, int y);
/**
 * @brief 绘制带步长的二值图像(8位/像素)
 * @param img_data: 图像数据指针(每个字节8个像素，高位在左)
 * @param img_width: 图像实际宽度(像素)
 * @param img_height: 图像高度(像素)
 * @param img_stride 图像步长，为0则不使用步长
 * @param x: 屏幕起始X坐标
 * @param y: 屏幕起始Y坐标
 */
void LCD_DrawBinaryImageStride_8Bit(const uint8_t *img_data, int img_width,
                                    int img_height, int img_stride, int x,
                                    int y);
// =============== 新增绘图函数 ===============
/**
 * @brief 绘制直线
 *
 * @param x0 起始点X坐标
 * @param y0 起始点Y坐标
 * @param x1 结束点X坐标
 * @param y1 结束点Y坐标
 * @param color 线条颜色 (RGB565)
 */
void LCD_DrawLine(int x0, int y0, int x1, int y1, uint16_t color);

/**
 * @brief 绘制空心矩形
 *
 * @param x 左上角X坐标
 * @param y 左上角Y坐标
 * @param w 宽度
 * @param h 高度
 * @param color 边框颜色 (RGB565)
 */
void LCD_DrawRect(int x, int y, int w, int h, uint16_t color);

/**
 * @brief 绘制空心圆
 *
 * @param x0 圆心X坐标
 * @param y0 圆心Y坐标
 * @param r 半径
 * @param color 圆边颜色 (RGB565)
 */
void LCD_DrawCircle(int x0, int y0, int r, uint16_t color);

/**
 * @brief 绘制填充圆
 *
 * @param x0 圆心X坐标
 * @param y0 圆心Y坐标
 * @param r 半径
 * @param color 填充颜色 (RGB565)
 */
void LCD_FillCircle(int x0, int y0, int r, uint16_t color);

/**
 * @brief 通过四个点绘制矩形
 *
 * 按照点顺序连接绘制矩形边框，点顺序应为顺时针或逆时针
 *
 * @param x0 点1的X坐标
 * @param y0 点1的Y坐标
 * @param x1 点2的X坐标
 * @param y1 点2的Y坐标
 * @param x2 点3的X坐标
 * @param y2 点3的Y坐标
 * @param x3 点4的X坐标
 * @param y3 点4的Y坐标
 * @param color 边框颜色 (RGB565)
 */
void LCD_DrawRectByPoints(int x0, int y0, int x1, int y1, int x2, int y2,
                          int x3, int y3, uint16_t color);
#endif // LCD_SIMULATOR_H