#include "power.h"
#ifdef ESP32
#include <Arduino.h>
#include <driver/gpio.h>
#include <esp_sleep.h>
#include "i2clock.h"
#include "pin_config.h"

// 80 MHz is the lowest that leaves the buses alone: I2C, I2S, SPI and USB all run
// from clocks that only change below it.
void powerDark(bool dark) { setCpuFrequencyMhz(dark ? 80 : 240); }

bool powerNap(uint32_t ms) {
  static bool pinsKept = false;
  if (!pinsKept) {
    // Asleep, every pin must go on doing what it was: the amplifier off, and the
    // screen and the touch chip out of reset.
    static const uint8_t PINS[] = { PA, LCD_RESET, LCD_CS, LCD_SCLK, TP_RESET, TP_INT, IIC_SDA,
                                    IIC_SCL, SDMMC_CS, SDMMC_CLK, SDMMC_CMD, SDMMC_DATA };
    for (uint8_t p : PINS) gpio_sleep_sel_dis((gpio_num_t)p);
    esp_sleep_enable_gpio_wakeup();
    pinsKept = true;
  }
  const gpio_num_t tp = (gpio_num_t)TP_INT;
  I2cGuard bus;                // nobody is half way through talking to a chip
  // Waking needs a LEVEL and the touch interrupt is an edge, on the same setting of
  // the same pin. With the interrupt left on, a low level would fire it for ever.
  gpio_intr_disable(tp);
  gpio_wakeup_enable(tp, GPIO_INTR_LOW_LEVEL);
  esp_sleep_enable_timer_wakeup((uint64_t)ms * 1000);
  const bool slept = esp_light_sleep_start() == ESP_OK;
  const bool touched = digitalRead(TP_INT) == LOW ||
                       (slept && (esp_sleep_get_wakeup_causes() & BIT(ESP_SLEEP_WAKEUP_GPIO)));
  gpio_wakeup_disable(tp);
  gpio_set_intr_type(tp, GPIO_INTR_NEGEDGE);
  gpio_intr_enable(tp);
  if (!slept) delay(ms);       // refused: at least do not spin
  return touched;
}
#endif
