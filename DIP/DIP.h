#ifndef _DIP_H_
#define _DIP_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "DIP_def.h"
#include "DIP_util.h"
#include <stdint.h>
/**
 * @brief 初始化DIP需要初始化的大小
 * @param  void
 * @return img_true成功，false失败
 */
img_bool DIP_Init(void);

#ifdef __cplusplus
}
#endif
#endif