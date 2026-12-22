#ifndef LED_H
#define LED_H

#include <Adafruit_NeoPixel.h>
#include <Arduino.h>

class LED
{
public:
    // Colors used to signal missing modules during normal operation.
    // Blue is also the steady glow while a BLE device is connected
    static constexpr uint32_t COLOR_BLUE = 0x0000FF;   // no bluetooth module
    static constexpr uint32_t COLOR_PURPLE = 0x8000FF; // no dust sensor
    static constexpr uint32_t COLOR_YELLOW = 0xFFC800; // no distance sensor
    static constexpr uint32_t COLOR_ORANGE = 0xFF7800; // no temperature/humidity sensor
    static constexpr uint32_t COLOR_RED = 0xFF0000;    // no acceleration sensor
    static constexpr uint32_t COLOR_WHITE = 0xFFFFFF;  // no display

    static constexpr uint8_t MAX_STATUS_FLASHES = 8;

    LED(uint8_t pin, uint16_t numPixels, uint8_t brightness = 50);
    void begin();

    // Rainbow animation, used while the box is starting up
    void startRainbow();

    // Normal operation: stay off (or glow blue while connected, see
    // setConnected), and every few seconds briefly flash each of the given
    // colors once (one per missing module)
    void showStatus(const uint32_t *flashColors, uint8_t count);

    // Glow blue between the status flashes while a BLE device is connected
    void setConnected(bool connected);

    void off();

private:
    enum Mode : uint8_t
    {
        MODE_OFF,
        MODE_RAINBOW,
        MODE_STATUS
    };

    uint32_t Wheel(byte WheelPos);
    void ensureTask();
    void runRainbow();
    void runStatus();
    void setColor(uint32_t color);
    // Shows the base color (off or blue) for up to ms, following connection
    // changes; returns early (false) if the mode changed meanwhile
    bool holdBaseColor(uint32_t ms);
    // Waits up to ms, returns early (false) if the mode changed meanwhile
    bool waitInMode(Mode mode, uint32_t ms);
    static void LEDTask(void *pvParameters);

    Adafruit_NeoPixel pixels;
    uint16_t hue;
    TaskHandle_t taskHandle;

    volatile Mode mode;
    uint32_t flashColors[MAX_STATUS_FLASHES];
    volatile uint8_t flashCount;
    volatile bool connected;
    uint8_t rainbowBrightness;
};

#endif
