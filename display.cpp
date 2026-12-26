#include "display.h"
#ifdef ESP32
#include <Arduino.h>
#include "Arduino_GFX_Library.h"
#include "pin_config.h"
#include <driver/spi_master.h>
#include <driver/gpio.h>
#include <esp_heap_caps.h>

namespace {

// A second device on the library's own SPI bus, same pins and chip select. The
// library keeps doing the commands; this one only sends pixels. Both take the
// bus before using it, which is why the bus is created as shared in the sketch.
struct SpiPort {
  Arduino_TFT *panel = nullptr;
  spi_device_handle_t dev = nullptr;
  uint16_t *buf[2] = { nullptr, nullptr };
  uint8_t at = 0;
  bool busy = false, first = true;
  spi_transaction_ext_t tr = {};

  void window(int x, int y, int w, int h) {
    panel->startWrite();
    panel->writeAddrWindow(x, y, w, h);
    panel->endWrite();
    spi_device_acquire_bus(dev, portMAX_DELAY);
    gpio_set_level((gpio_num_t)LCD_CS, 0);
    first = true;
  }
  uint16_t *buffer() { return buf[at]; }
  void wait() {
    if (busy) spi_device_polling_end(dev, portMAX_DELAY);
    busy = false;
  }
  void submit(int n) {
    wait();
    if (first) {
      tr.base.flags = SPI_TRANS_MODE_QIO;
      tr.base.cmd = 0x32;
      tr.base.addr = 0x003C00;
      first = false;
    } else {
      tr.base.flags = SPI_TRANS_MODE_QIO | SPI_TRANS_VARIABLE_CMD |
                      SPI_TRANS_VARIABLE_ADDR | SPI_TRANS_VARIABLE_DUMMY;
    }
    tr.base.tx_buffer = buf[at];
    tr.base.length = (size_t)n * 16;
    busy = spi_device_polling_start(dev, &tr.base, portMAX_DELAY) == ESP_OK;
    at ^= 1;
  }
  void finish() {
    wait();
    gpio_set_level((gpio_num_t)LCD_CS, 1);
    spi_device_release_bus(dev);
  }
} port;

bool ready = false, sentWhole = false;

}  // namespace

bool panelBegin(Arduino_TFT *panel, int hz) {
  if (!FAST_FLUSH) return false;
  port.panel = panel;
  for (auto &b : port.buf) {
    b = (uint16_t *)heap_caps_aligned_alloc(16, PANEL_CHUNK * 2, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    if (!b) return false;
  }
  spi_device_interface_config_t c = {};      // as in Arduino_ESP32QSPI::begin()
  c.command_bits = 8;
  c.address_bits = 24;
  c.mode = 0;
  c.clock_source = SPI_CLK_SRC_DEFAULT;
  c.clock_speed_hz = hz;
  c.spics_io_num = -1;
  c.flags = SPI_DEVICE_HALFDUPLEX;
  c.queue_size = 1;
  ready = spi_bus_add_device(SPI2_HOST, &c, &port.dev) == ESP_OK;
  return ready;
}

bool panelReady() { return ready; }

void panelFrame(const uint16_t *fb) {
  // once with the corners, so no power-on noise is left in them
  panelSend(port, fb, (const uint16_t *)nullptr, 0, 0, !sentWhole);
  sentWhole = true;
}

void panelSlide(const uint16_t *to, const uint16_t *from, int offX, int offY) {
  panelSend(port, to, from, offX, offY);
}
#endif
