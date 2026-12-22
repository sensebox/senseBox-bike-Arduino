#include "LED.h"

// Timing of the status pattern
static const uint32_t STATUS_PERIOD_MS = 3000; // time between flash sequences
static const uint32_t FLASH_ON_MS = 200;       // duration of a single flash
static const uint32_t FLASH_GAP_MS = 150;      // dark gap around each flash

// Brightness during normal operation (the startup rainbow uses the brightness
// passed to the constructor)
static const uint8_t STATUS_BRIGHTNESS = 25;

// Constructor
LED::LED(uint8_t pin, uint16_t numPixels, uint8_t brightness)
    : pixels(numPixels, pin, NEO_GRB + NEO_KHZ800), hue(0), taskHandle(NULL),
      mode(MODE_OFF), flashCount(0), connected(false), rainbowBrightness(brightness)
{
    pixels.setBrightness(brightness);
}

// Initialize the NeoPixel strip
void LED::begin()
{
    pixels.begin();
}

void LED::startRainbow()
{
    mode = MODE_RAINBOW;
    ensureTask();
}

void LED::showStatus(const uint32_t *colors, uint8_t count)
{
    if (count > MAX_STATUS_FLASHES)
    {
        count = MAX_STATUS_FLASHES;
    }
    // Switch mode away first so the task never reads a half-written list
    mode = MODE_OFF;
    for (uint8_t i = 0; i < count; i++)
    {
        flashColors[i] = colors[i];
    }
    flashCount = count;
    mode = MODE_STATUS;
    ensureTask();
}

void LED::setConnected(bool isConnected)
{
    connected = isConnected;
}

void LED::off()
{
    mode = MODE_OFF;
    ensureTask();
}

void LED::ensureTask()
{
    if (taskHandle != NULL)
    {
        return;
    }
    xTaskCreate(
        LEDTask,    // Task function
        "LED Task", // Name of the task (for debugging)
        2048,       // Stack size
        this,       // Task input parameter (this LED instance)
        1,          // Priority of the task
        &taskHandle // Task handle
    );
}

void LED::setColor(uint32_t color)
{
    pixels.setPixelColor(0, color);
    pixels.show();
}

bool LED::holdBaseColor(uint32_t ms)
{
    while (ms > 0)
    {
        if (mode != MODE_STATUS)
        {
            return false;
        }
        setColor(connected ? COLOR_BLUE : 0);
        uint32_t step = ms < 20 ? ms : 20;
        vTaskDelay(pdMS_TO_TICKS(step));
        ms -= step;
    }
    return mode == MODE_STATUS;
}

bool LED::waitInMode(Mode expected, uint32_t ms)
{
    // Sleep in small steps so mode changes are picked up quickly
    while (ms > 0)
    {
        if (mode != expected)
        {
            return false;
        }
        uint32_t step = ms < 20 ? ms : 20;
        vTaskDelay(pdMS_TO_TICKS(step));
        ms -= step;
    }
    return mode == expected;
}

// Task function: the only place that writes to the LED
void LED::LEDTask(void *pvParameters)
{
    LED *led = static_cast<LED *>(pvParameters);

    while (true)
    {
        switch (led->mode)
        {
        case MODE_RAINBOW:
            led->pixels.setBrightness(led->rainbowBrightness);
            led->runRainbow();
            break;
        case MODE_STATUS:
            led->pixels.setBrightness(STATUS_BRIGHTNESS);
            led->runStatus();
            break;
        case MODE_OFF:
        default:
            led->setColor(0);
            vTaskDelay(pdMS_TO_TICKS(100));
            break;
        }
    }
}

// Advance the rainbow by one step
void LED::runRainbow()
{
    setColor(Wheel(hue));
    hue = (hue + 1) % 256;
    vTaskDelay(pdMS_TO_TICKS(5));
}

// One cycle of the status pattern: off (or blue while connected), then one
// flash per missing module, each surrounded by a dark gap
void LED::runStatus()
{
    if (!holdBaseColor(STATUS_PERIOD_MS))
    {
        return;
    }

    uint8_t count = flashCount;
    for (uint8_t i = 0; i < count; i++)
    {
        setColor(0);
        if (!waitInMode(MODE_STATUS, FLASH_GAP_MS))
            return;
        setColor(flashColors[i]);
        if (!waitInMode(MODE_STATUS, FLASH_ON_MS))
            return;
    }
    if (count > 0)
    {
        setColor(0);
        waitInMode(MODE_STATUS, FLASH_GAP_MS);
    }
}

// Private function to generate rainbow colors across 0-255 positions
uint32_t LED::Wheel(byte WheelPos)
{
    WheelPos = 255 - WheelPos;
    if (WheelPos < 85)
    {
        return pixels.Color(255 - WheelPos * 3, 0, WheelPos * 3);
    }
    else if (WheelPos < 170)
    {
        WheelPos -= 85;
        return pixels.Color(0, WheelPos * 3, 255 - WheelPos * 3);
    }
    else
    {
        WheelPos -= 170;
        return pixels.Color(WheelPos * 3, 255 - WheelPos * 3, 0);
    }
}
