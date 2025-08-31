#include "DIP.h"
#include "DIP_utils.h"
img_bool DIP_Init(void) {
    init_gray_lut();
    return img_true;
}