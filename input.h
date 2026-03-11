#ifndef INPUT_H
#define INPUT_H

#include <Arduino.h>

/* 方向状态 */
typedef enum
{
    INPUT_DIR_NONE = 0,
    INPUT_DIR_UP,
    INPUT_DIR_DOWN,
    INPUT_DIR_LEFT,
    INPUT_DIR_RIGHT
} INPUT_DIR;

/* 输入事件 */
typedef enum
{
    INPUT_EVENT_NONE = 0,
    INPUT_EVENT_UP,
    INPUT_EVENT_DOWN,
    INPUT_EVENT_LEFT,
    INPUT_EVENT_RIGHT,

    INPUT_EVENT_SELECT,         /* SW短按 */
    INPUT_EVENT_SELECT_LONG,    /* SW长按成立一次 */
    INPUT_EVENT_SELECT_REPEAT   /* SW长按后的连发 */
} INPUT_EVENT;

/* 初始化输入模块 */
void input_init(uint8_t pin_vrx, uint8_t pin_vry, uint8_t pin_sw);

/* 每帧更新一次 */
void input_update(void);

/* 获取当前方向状态 */
INPUT_DIR input_get_dir(void);

/* 获取当前事件
   注意：该函数会取走本次事件，取完后内部清空 */
INPUT_EVENT input_get_event(void);

/* 获取原始值 */
uint16_t input_get_raw_x(void);
uint16_t input_get_raw_y(void);
uint8_t input_get_raw_sw(void);

/* 设置方向阈值 */
void input_set_thresholds(uint16_t x_low, uint16_t x_high, uint16_t y_low, uint16_t y_high);

/* 设置方向翻转：0=不翻转，1=翻转 */
void input_set_invert(uint8_t invert_x, uint8_t invert_y);

/* 设置方向长按连发参数（毫秒）
   first_delay_ms：首次按住后的等待时间
   repeat_delay_ms：后续连发间隔 */
void input_set_repeat(uint32_t first_delay_ms, uint32_t repeat_delay_ms);

/* 设置按钮去抖时间（毫秒） */
void input_set_button_debounce(uint32_t debounce_ms);

/* 设置SW按钮长按参数（毫秒）
   long_press_ms：达到长按的判定时间
   repeat_delay_ms：长按成立后的连发间隔 */
void input_set_button_long_press(uint32_t long_press_ms, uint32_t repeat_delay_ms);

#endif