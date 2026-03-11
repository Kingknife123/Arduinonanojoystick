
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "input.h"
//====================
// 主菜单数据
//====================

//====================
// OLED 基本参数
//====================
#define OLED_W     128
#define OLED_H     64
#define OLED_ADDR  0x3C
#define OLED_RESET -1

//====================
// SSD1306 显示对象
//====================
static Adafruit_SSD1306 display(OLED_W, OLED_H, &Wire, OLED_RESET);

// 菜单标题
static const char* g_menu_title = "Main Menu";

// 菜单项列表
static const char* g_menu_items[] = {
  "Games",
  "Tools",
  "Settings",
  "About"
};

// 菜单项数量
static const int g_menu_count = sizeof(g_menu_items) / sizeof(g_menu_items[0]);

// 当前选中项
static int g_menu_selected = 0;

// 菜单开始绘制的 Y 坐标
static const int g_menu_start_y = 16;

// 每一项菜单之间的行距
static const int g_menu_line_h = 12;

static void menu_render(void)
{
  int i;
  int y;

  display.clearDisplay();

  // 画标题
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.print(g_menu_title);

  // 画标题下方分割线
  display.drawLine(0, 10, 127, 10, SSD1306_WHITE);

  // 画菜单项
  for (i = 0; i < g_menu_count; i++)
  {
    y = g_menu_start_y + i * g_menu_line_h;

    if (i == g_menu_selected)
    {
      // 当前选中项：白底黑字
      display.fillRect(0, y - 1, 128, 10, SSD1306_WHITE);
      display.setTextColor(SSD1306_BLACK, SSD1306_WHITE);
    }
    else
    {
      // 普通项：黑底白字
      display.setTextColor(SSD1306_WHITE, SSD1306_BLACK);
    }

    display.setCursor(2, y);
    display.print(g_menu_items[i]);
  }

  display.display();
}

static void menu_update(void)
{
  INPUT_EVENT ev;

  // 先更新输入模块
  input_update();

  // 取出本次事件
  ev = input_get_event();

  // 根据事件更新选中项
  if (ev == INPUT_EVENT_UP)
  {
    if (g_menu_selected > 0)
    {
      g_menu_selected--;
    }
  }
  else if (ev == INPUT_EVENT_DOWN)
  {
    if (g_menu_selected < (g_menu_count - 1))
    {
      g_menu_selected++;
    }
  }
}

void setup()
{
      Wire.begin();

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR))
  {
    while (1)
    {
    }
  }

  display.clearDisplay();
  display.display();
  input_init(A0, A1, 2);

  menu_render();
}

void loop()
{
    menu_update();
    menu_render();

}