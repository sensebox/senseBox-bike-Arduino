#include "Display.h"
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <QRCodeGenerator.h>
#include <Adafruit_MAX1704X.h>

#include "../ble/BLEModule.h"
#include "../sensors/BatterySensor/BatterySensor.h"
#include "../sensors/TempHumiditySensor/TempHumiditySensor.h"
#include "../sensors/DustSensor/DustSensor.h"
#include "../sensors/DistanceSensor/DistanceSensor.h"
#include "../sensors/AccelerationSensor/AccelerationSensor.h"
#include "bitmaps.h"

Adafruit_SSD1306 SBDisplay::display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
QRCode SBDisplay::qrcode;
bool SBDisplay::displayFound = false;
int SBDisplay::missingRowCount = 0;
int SBDisplay::missingScrollOffset = 0;
unsigned long SBDisplay::lastScrollMillis = 0;

float batteryCharge = 0;

TaskHandle_t xBicycleAnimationTaskHandle;
bool isBicycleAnimationShowing = false;
String loadingMessage;
float loadingProgress;

String bleId = "";

void SBDisplay::bicycleAnimationTask(void *pvParameter)
{
  int prgsW = 120;
  int prgsH = 2;

  while (1)
  {
    for (int i = 0; i < 36; i++)
    {
      display.clearDisplay();
      display.drawBitmap(32, -10, bicycle_loading_bitmap[i], 64, 64, 1); // this displays each frame hex value
      drawProgressbar(4, (SCREEN_HEIGHT - 12) - prgsH - 8, prgsW, prgsH, loadingProgress * 100);
      display.setCursor(4, SCREEN_HEIGHT - 12);
      display.setTextSize(1);
      display.setTextColor(WHITE, BLACK);
      display.println(loadingMessage);
      display.display();
      vTaskDelay(pdMS_TO_TICKS(100));

      if (!isBicycleAnimationShowing)
      {
        vTaskDelete(xBicycleAnimationTaskHandle);
      }
    }
  }
}

void SBDisplay::begin()
{
  // display.begin() only fails if the frame buffer can't be allocated, it
  // does not check whether a display is connected. Probe the I2C address too.
  bool initialized = display.begin(SSD1306_SWITCHCAPVCC, 0x3D);
  Wire.beginTransmission(0x3D);
  displayFound = initialized && Wire.endTransmission() == 0;
  if (!displayFound) {
    Serial.println(F("could not find a valid SSD1306 display, check wiring!"));
  }
  display.setRotation(2);
  display.display();
  delay(100);
  display.clearDisplay();
}

bool SBDisplay::isPresent()
{
  return displayFound;
}

void SBDisplay::drawProgressbar(int x, int y, int width, int height, int progress)
{
  progress = progress > 100 ? 100 : progress; // set the progress value to 100
  progress = progress < 0 ? 0 : progress;     // start the counting to 0-100
  float bar = ((float)(width - 1) / 100) * progress;
  display.drawRect(x, y, width, height + 4, WHITE);
  display.fillRect(x + 2, y + 2, bar - 3, height, WHITE); // initailize the graphics fillRect(int x, int y, int width, int height)
}

void SBDisplay::drawBattery(int x, int y, int width, int height)
{
  if (!BatterySensor::isPresent())
  {
    display.setCursor(x + (width / 2) - 2, y);
    display.setTextSize(1);
    display.setTextColor(WHITE, BLACK);
    display.setTextWrap(false);
    display.println("?");
    display.setTextWrap(true);
    display.setCursor(0, 0);
    return;
  }

  batteryCharge = BatterySensor::getBatteryCharge();
  drawProgressbar(x, y, width, height, batteryCharge);
  display.fillRect(x + width, y + 2, 2, height, WHITE);
  if (BatterySensor::getBatteryChargeRate() > 0)
  {
    display.setCursor(x - 6, y);
    display.setTextSize(1);
    display.setTextColor(WHITE, BLACK);
    display.setTextWrap(false);
    display.println("+");
    display.setTextWrap(true);
    display.setCursor(0, 0);
  }
}

void SBDisplay::showLoading(String msg, float val)
{
  if (!isBicycleAnimationShowing)
  {
    isBicycleAnimationShowing = true;
    xTaskCreate(&bicycleAnimationTask, "bicycle_animation_task", 1536, (void *)NULL, 1, &xBicycleAnimationTaskHandle);
  }
  loadingMessage = msg;
  loadingProgress = val;
}

void SBDisplay::showLoadingError(String msg, String subMsg)
{
  if (isBicycleAnimationShowing)
  {
    isBicycleAnimationShowing = false;
  }

  display.clearDisplay();
  display.display();
  delay(10);  // Brief delay to ensure display is cleared
  display.clearDisplay();

  // Draw warning symbol centered at the top
  int symbolX = (SCREEN_WIDTH - 32) / 2;  // Center horizontally (32 is symbol width)
  int symbolY = 2;  // Position from top
  display.drawBitmap(symbolX, symbolY, warning_symbol, 32, 32, WHITE);

  // Error message below the triangle
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.setCursor(4, SCREEN_HEIGHT - 24);
  display.println(msg);

  // Optional subtitle below the error message
  if (subMsg.length() > 0)
  {
    display.setCursor(4, SCREEN_HEIGHT - 12);
    display.println(subMsg);
  }

  display.display();
}

void SBDisplay::showSystemStatus()
{
  if (isBicycleAnimationShowing)
  {
    isBicycleAnimationShowing = false;
  }

  display.clearDisplay();

  display.setCursor(0, 0);
  display.println("");
  display.setTextSize(1);
  display.setTextColor(WHITE, BLACK);

  display.println(F("Batt Percent: "));
  display.setTextSize(1);
  display.print(batteryCharge, 1);
  display.println(" %");

  drawBattery(0, 0, 16, 4);

  display.display();
}

void SBDisplay::showConnectionScreen()
{
  if (isBicycleAnimationShowing)
  {
    isBicycleAnimationShowing = false;
  }

  String bleIdBrackets = "[" + bleId + "]";
  String name = "senseBox:bike " + bleIdBrackets;
  String bleIdBegin = bleIdBrackets.substring(0, bleIdBrackets.length() / 2);
  String bleIdEnd = bleIdBrackets.substring(bleIdBrackets.length() / 2);
  const char *message[] = {
      "senseBox",
      "bike",
      bleIdBegin.c_str(),
      bleIdEnd.c_str()};

  // drawQrCode(name.c_str(), message);

  display.clearDisplay();
  display.setTextSize(1);


  if (BLEModule::isConnected())
  {
    display.drawBitmap(SCREEN_WIDTH - 15, 10, bluetooth_icon_bitmap, 8, 11, SSD1306_WHITE);
  }

  display.setCursor(0, 0);
  display.println("senseBox:bike");
  
  display.setCursor(0, 12);
  display.println(bleIdBrackets);

  const char *missingModules[] = {
      BLEModule::isPresent() ? nullptr : "no Bluetooth",
      BatterySensor::isPresent() ? nullptr : "no Battery Sensor",
      TempHumiditySensor::isPresent() ? nullptr : "no Temp/Hum. Sensor",
      DustSensor::isPresent() ? nullptr : "no Dust Sensor",
      DistanceSensor::isPresent() ? nullptr : "no Dist. Sensor",
      AccelerationSensor::isPresent() ? nullptr : "no Acc. Sensor"};
  const int numModules = sizeof(missingModules) / sizeof(missingModules[0]);

  // One row per missing module
  const char *rows[numModules];
  int rowCount = 0;
  for (const char *missingModule : missingModules)
  {
    if (missingModule != nullptr)
    {
      rows[rowCount++] = missingModule;
    }
  }

  missingRowCount = rowCount;
  int maxOffset = rowCount > MISSING_VISIBLE_ROWS ? rowCount - MISSING_VISIBLE_ROWS : 0;
  if (missingScrollOffset > maxOffset)
  {
    missingScrollOffset = 0;
  }

  const int lineHeight = 8;
  for (int i = 0; i < MISSING_VISIBLE_ROWS && missingScrollOffset + i < rowCount; i++)
  {
    display.setCursor(0, 40 + i * lineHeight);
    display.println(rows[missingScrollOffset + i]);
  }

  drawBattery(SCREEN_WIDTH - 20, 0, 16, 4);
  display.display();
}

void SBDisplay::updateScroll()
{
  // Nothing to scroll if the missing list fits into the visible rows
  if (missingRowCount <= MISSING_VISIBLE_ROWS)
  {
    return;
  }
  unsigned long now = millis();
  if (now - lastScrollMillis < SCROLL_INTERVAL_MS)
  {
    return;
  }
  lastScrollMillis = now;
  // Move down one row at a time, start over at the top after the last row
  missingScrollOffset = (missingScrollOffset + 1) % (missingRowCount - MISSING_VISIBLE_ROWS + 1);
  showConnectionScreen();
}

void SBDisplay::drawQrCode(const char *qrStr, const char *lines[])
{
  if (isBicycleAnimationShowing)
  {
    isBicycleAnimationShowing = false;
  }

  display.clearDisplay();
  display.setTextSize(1);

  uint8_t qrcodeData[qrcode_getBufferSize(3)];
  qrcode_initText(&qrcode, qrcodeData, 3, ECC_MEDIUM, qrStr);

  // Text starting point
  int cursor_start_y = 10;
  int cursor_start_x = 4;
  int font_height = 12;

  // QR Code Starting Point
  int offset_x = 62;
  int offset_y = 3;

  for (int y = 0; y < qrcode.size; y++)
  {
    for (int x = 0; x < qrcode.size; x++)
    {
      int newX = offset_x + (x * 2);
      int newY = offset_y + (y * 2);

      if (qrcode_getModule(&qrcode, x, y))
      {
        display.fillRect(newX, newY, 2, 2, 1);
      }
      else
      {
        display.fillRect(newX, newY, 2, 2, 0);
      }
    }
  }
  display.setTextColor(1, 0);
  for (int i = 0; i < 4; i++)
  {
    display.setCursor(cursor_start_x, cursor_start_y + font_height * i);
    display.println(lines[i]);
  }
}

void SBDisplay::readBleId()
{
  bleId = SenseBoxBLE::getMCUId();
}