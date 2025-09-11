#include "DIP.h"
#include "DIP_utils.h"
img_bool DIP_Init(void) {
    init_rgb565_to_gray_Lut();
    init_log_lut();
    return img_true;
}
