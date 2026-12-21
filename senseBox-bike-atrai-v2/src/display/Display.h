#ifndef MY_DISPLAY_H
#define MY_DISPLAY_H

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <QRCodeGenerator.h>

#include <Arduino.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

class SBDisplay
{
public:
  static void begin();
  static bool isPresent();
  static void showSystemStatus();
  static void showConnectionScreen();
  // Scrolls the list of missing modules on the connection screen if it is
  // longer than the visible rows. Call this regularly from the main loop.
  static void updateScroll();
  static void drawQrCode(const char *qrStr, const char *lines[]);
  static void showLoading(String msg, float val);
  static void showLoadingError(String msg, String subMsg = "");
  static void drawProgressbar(int x, int y, int width, int height, int progress);
  static void drawBattery(int x, int y, int width, int height);
  static void bicycleAnimationTask(void *pvParams);
  static void readBleId();

private:
  static Adafruit_SSD1306 display;
  static QRCode qrcode;
  static bool displayFound;

  static const int MISSING_VISIBLE_ROWS = 3;
  static const unsigned long SCROLL_INTERVAL_MS = 2000;
  static int missingRowCount;
  static int missingScrollOffset;
  static unsigned long lastScrollMillis;
};
#endif // MY_DISPLAY_H