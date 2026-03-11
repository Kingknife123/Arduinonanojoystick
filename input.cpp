#include "input.h"

/* 摇杆引脚 */
static uint8_t g_pin_vrx = 0;
static uint8_t g_pin_vry = 0;
static uint8_t g_pin_sw  = 0;

/* 原始输入值 */
static uint16_t g_raw_x = 0;
static uint16_t g_raw_y = 0;
static uint8_t g_raw_sw = 1;

/* 阈值 */
static uint16_t g_x_low  = 300;
static uint16_t g_x_high = 700;
static uint16_t g_y_low  = 300;
static uint16_t g_y_high = 700;

/* 方向翻转 */
static uint8_t g_invert_x = 0;
static uint8_t g_invert_y = 0;

/* 当前方向状态 */
static uint8_t g_current_dir = INPUT_DIR_NONE;
static uint8_t g_last_dir = INPUT_DIR_NONE;

/* 当前事件 */
static uint8_t g_event = INPUT_EVENT_NONE;

/* 方向长按连发参数 */
static uint32_t g_first_delay_ms  = 300;
static uint32_t g_repeat_delay_ms = 120;

/* 方向计时 */
static uint32_t g_dir_press_time_ms = 0;
static uint32_t g_dir_last_repeat_ms = 0;

/* 按钮去抖参数 */
static uint32_t g_button_debounce_ms = 25;

/* 按钮去抖状态 */
static uint8_t g_button_raw_last = 1;
static uint8_t g_button_stable = 1;
static uint32_t g_button_change_time_ms = 0;

/* SW按钮短按/长按/连发参数 */
static uint32_t g_button_long_press_ms = 500;
static uint32_t g_button_repeat_delay_ms = 150;

/* SW按钮状态记录 */
static uint32_t g_button_press_time_ms = 0;
static uint32_t g_button_last_repeat_ms = 0;
static uint8_t g_button_long_fired = 0;

/* 内部函数声明 */
static INPUT_DIR input_decode_dir(uint16_t x, uint16_t y);
static INPUT_EVENT input_dir_to_event(INPUT_DIR dir);
static void input_update_button(uint32_t now_ms);
static void input_update_direction(uint32_t now_ms);

/* 初始化 */
void input_init(uint8_t pin_vrx, uint8_t pin_vry, uint8_t pin_sw)
{
    g_pin_vrx = pin_vrx;
    g_pin_vry = pin_vry;
    g_pin_sw  = pin_sw;

    pinMode(g_pin_sw, INPUT_PULLUP);

    g_raw_x = 0;
    g_raw_y = 0;
    g_raw_sw = 1;

    g_current_dir = INPUT_DIR_NONE;
    g_last_dir = INPUT_DIR_NONE;
    g_event = INPUT_EVENT_NONE;

    g_dir_press_time_ms = 0;
    g_dir_last_repeat_ms = 0;

    g_button_raw_last = 1;
    g_button_stable = 1;
    g_button_change_time_ms = millis();

    g_button_press_time_ms = 0;
    g_button_last_repeat_ms = 0;
    g_button_long_fired = 0;
}

/* 每帧更新 */
void input_update(void)
{
    uint32_t now_ms;

    now_ms = millis();

    g_event = INPUT_EVENT_NONE;

    g_raw_x = analogRead(g_pin_vrx);
    g_raw_y = analogRead(g_pin_vry);
    g_raw_sw = (uint8_t)digitalRead(g_pin_sw);

    input_update_button(now_ms);

    /* 如果按钮已经产生事件，则本帧优先返回按钮事件 */
    if (g_event != INPUT_EVENT_NONE)
    {
        return;
    }

    input_update_direction(now_ms);
}

/* 获取当前方向状态 */
INPUT_DIR input_get_dir(void)
{
    return (INPUT_DIR)g_current_dir;
}

/* 获取当前事件，并清空 */
INPUT_EVENT input_get_event(void)
{
    uint8_t ev;

    ev = g_event;
    g_event = INPUT_EVENT_NONE;

    return (INPUT_EVENT)ev;
}

/* 获取原始值 */
uint16_t input_get_raw_x(void)
{
    return g_raw_x;
}

uint16_t input_get_raw_y(void)
{
    return g_raw_y;
}

uint8_t input_get_raw_sw(void)
{
    return g_raw_sw;
}

/* 设置阈值 */
void input_set_thresholds(uint16_t x_low, uint16_t x_high, uint16_t y_low, uint16_t y_high)
{
    g_x_low  = x_low;
    g_x_high = x_high;
    g_y_low  = y_low;
    g_y_high = y_high;
}

/* 设置方向翻转 */
void input_set_invert(uint8_t invert_x, uint8_t invert_y)
{
    g_invert_x = invert_x;
    g_invert_y = invert_y;
}

/* 设置方向长按连发 */
void input_set_repeat(uint32_t first_delay_ms, uint32_t repeat_delay_ms)
{
    g_first_delay_ms  = first_delay_ms;
    g_repeat_delay_ms = repeat_delay_ms;
}

/* 设置按钮去抖 */
void input_set_button_debounce(uint32_t debounce_ms)
{
    g_button_debounce_ms = debounce_ms;
}

/* 设置SW按钮长按参数 */
void input_set_button_long_press(uint32_t long_press_ms, uint32_t repeat_delay_ms)
{
    g_button_long_press_ms = long_press_ms;
    g_button_repeat_delay_ms = repeat_delay_ms;
}

/* 按钮更新 */
static void input_update_button(uint32_t now_ms)
{
    uint8_t raw_now;

    raw_now = g_raw_sw;

    /* 原始值变化，记录变化时间 */
    if (raw_now != g_button_raw_last)
    {
        g_button_raw_last = raw_now;
        g_button_change_time_ms = now_ms;
    }

    /* 去抖后确认稳定状态 */
    if ((now_ms - g_button_change_time_ms) >= g_button_debounce_ms)
    {
        if (g_button_stable != raw_now)
        {
            g_button_stable = raw_now;

            /* 稳定按下 */
            if (g_button_stable == 0)
            {
                g_button_press_time_ms = now_ms;
                g_button_last_repeat_ms = now_ms;
                g_button_long_fired = 0;
            }
            /* 稳定松开 */
            else
            {
                /* 如果松开前还没达到长按，则判定为短按 */
                if (g_button_long_fired == 0)
                {
                    g_event = INPUT_EVENT_SELECT;
                }

                g_button_press_time_ms = 0;
                g_button_last_repeat_ms = 0;
                g_button_long_fired = 0;
            }
        }
    }

    /* 只有稳定按下时，才继续判断长按和连发 */
    if (g_button_stable == 0)
    {
        /* 长按成立一次 */
        if (g_button_long_fired == 0)
        {
            if ((now_ms - g_button_press_time_ms) >= g_button_long_press_ms)
            {
                g_button_long_fired = 1;
                g_button_last_repeat_ms = now_ms;
                g_event = INPUT_EVENT_SELECT_LONG;
                return;
            }
        }
        else
        {
            /* 长按成立后开始连发 */
            if ((now_ms - g_button_last_repeat_ms) >= g_button_repeat_delay_ms)
            {
                g_button_last_repeat_ms = now_ms;
                g_event = INPUT_EVENT_SELECT_REPEAT;
                return;
            }
        }
    }
}

/* 方向更新 */
static void input_update_direction(uint32_t now_ms)
{
    INPUT_DIR new_dir;

    new_dir = input_decode_dir(g_raw_x, g_raw_y);
    g_current_dir = (uint8_t)new_dir;

    /* 当前无方向，重置方向计时 */
    if (new_dir == INPUT_DIR_NONE)
    {
        g_last_dir = INPUT_DIR_NONE;
        g_dir_press_time_ms = 0;
        g_dir_last_repeat_ms = 0;
        return;
    }

    /* 新方向第一次按下，立即触发一次 */
    if ((uint8_t)new_dir != g_last_dir)
    {
        g_last_dir = (uint8_t)new_dir;
        g_dir_press_time_ms = now_ms;
        g_dir_last_repeat_ms = now_ms;
        g_event = (uint8_t)input_dir_to_event(new_dir);
        return;
    }

    /* 同方向按住，按设定节奏连发 */
    if ((now_ms - g_dir_press_time_ms) >= g_first_delay_ms)
    {
        if ((now_ms - g_dir_last_repeat_ms) >= g_repeat_delay_ms)
        {
            g_dir_last_repeat_ms = now_ms;
            g_event = (uint8_t)input_dir_to_event(new_dir);
            return;
        }
    }
}

/* ADC 转方向
   当前这版按你前面测试后的映射来写：
   x小 -> UP
   x大 -> DOWN
   y小 -> RIGHT
   y大 -> LEFT
*/
static INPUT_DIR input_decode_dir(uint16_t x, uint16_t y)
{
    INPUT_DIR dir_x;
    INPUT_DIR dir_y;

    dir_x = INPUT_DIR_NONE;
    dir_y = INPUT_DIR_NONE;

    if (x < g_x_low)
    {
        dir_x = g_invert_x ? INPUT_DIR_DOWN : INPUT_DIR_UP;
    }
    else if (x > g_x_high)
    {
        dir_x = g_invert_x ? INPUT_DIR_UP : INPUT_DIR_DOWN;
    }

    if (y < g_y_low)
    {
        dir_y = g_invert_y ? INPUT_DIR_LEFT : INPUT_DIR_RIGHT;
    }
    else if (y > g_y_high)
    {
        dir_y = g_invert_y ? INPUT_DIR_RIGHT : INPUT_DIR_LEFT;
    }

    /* 默认上下优先 */
    if (dir_x != INPUT_DIR_NONE)
    {
        return dir_x;
    }

    if (dir_y != INPUT_DIR_NONE)
    {
        return dir_y;
    }

    return INPUT_DIR_NONE;
}

/* 方向转事件 */
static INPUT_EVENT input_dir_to_event(INPUT_DIR dir)
{
    switch (dir)
    {
        case INPUT_DIR_UP:
            return INPUT_EVENT_UP;

        case INPUT_DIR_DOWN:
            return INPUT_EVENT_DOWN;

        case INPUT_DIR_LEFT:
            return INPUT_EVENT_LEFT;

        case INPUT_DIR_RIGHT:
            return INPUT_EVENT_RIGHT;

        default:
            return INPUT_EVENT_NONE;
    }
}

