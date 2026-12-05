// Waveshare ESP32-S3-Touch-LCD-7 (800x480 RGB, GT911 터치, CH422G IO 확장칩)
//
// 화면이 좌우로 흔들리는 현상(RGB 화면 + PSRAM + Wi-Fi 조합에서 흔함)을 막기 위해
// ESP-IDF의 RGB 패널 드라이버를 "바운스 버퍼" 방식으로 직접 사용합니다.
// (arduino-esp32 3.x 이상 필요)
#pragma once
#include <Arduino.h>
#include <Wire.h>
#include "esp_idf_version.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_rgb.h"

class Board {
 public:
  static const int W = 800, H = 480;
  bool touchFound = false;

  bool begin() {
    Wire.begin(PIN_SDA, PIN_SCL, 400000);
    // CH422G: IO0~7을 출력 모드로
    Wire.beginTransmission(0x24);
    Wire.write(0x01);
    Wire.endTransmission();
    // TP_RST=1, 백라이트=0, LCD_RST=1, SD_CS=1, USB_SEL=0(USB 모드)
    exio_ = EX_TP_RST | EX_LCD_RST | EX_SD_CS;
    writeExio();

    // LCD 리셋
    setExio(EX_LCD_RST, false);
    delay(10);
    setExio(EX_LCD_RST, true);
    delay(100);

    // 터치(GT911) 리셋 — INT를 Low로 두고 리셋하면 주소가 0x5D로 정해짐
    pinMode(PIN_TP_INT, OUTPUT);
    digitalWrite(PIN_TP_INT, LOW);
    delay(10);
    setExio(EX_TP_RST, false);
    delay(100);
    setExio(EX_TP_RST, true);
    delay(200);
    pinMode(PIN_TP_INT, INPUT);
    delay(50);
    for (uint8_t a : {(uint8_t)0x5D, (uint8_t)0x14}) {
      Wire.beginTransmission(a);
      if (Wire.endTransmission() == 0) { gtAddr_ = a; touchFound = true; break; }
    }

    // RGB 패널
    esp_lcd_rgb_panel_config_t cfg = {};
    cfg.clk_src = LCD_CLK_SRC_DEFAULT;
    cfg.timings.pclk_hz = 16 * 1000 * 1000;
    cfg.timings.h_res = W;
    cfg.timings.v_res = H;
    cfg.timings.hsync_pulse_width = 4;
    cfg.timings.hsync_back_porch = 8;
    cfg.timings.hsync_front_porch = 8;
    cfg.timings.vsync_pulse_width = 4;
    cfg.timings.vsync_back_porch = 8;
    cfg.timings.vsync_front_porch = 8;
    cfg.timings.flags.pclk_active_neg = 1;
    cfg.data_width = 16;
    cfg.bits_per_pixel = 16;
    cfg.num_fbs = 1;
    cfg.bounce_buffer_size_px = W * 10;  // 흔들림 방지의 핵심
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 3, 0)
    cfg.dma_burst_size = 64;
#else
    cfg.sram_trans_align = 4;
    cfg.psram_trans_align = 64;
#endif
    setPin(cfg.hsync_gpio_num, 46);
    setPin(cfg.vsync_gpio_num, 3);
    setPin(cfg.de_gpio_num, 5);
    setPin(cfg.pclk_gpio_num, 7);
    setPin(cfg.disp_gpio_num, -1);
    // 그리기 버퍼(LovyanGFX 스프라이트)는 RGB565의 상위 바이트가 먼저 오므로,
    // 데이터 핀을 8개씩 맞바꿔 연결해 변환 없이 그대로 내보냄.
    //   기본 순서: B3 B4 B5 B6 B7 G2 G3 G4 | G5 G6 G7 R3 R4 R5 R6 R7
    static const int PINS[16] = {48, 47, 21, 1, 2, 42, 41, 40, 14, 38, 18, 17, 10, 39, 0, 45};
    for (int i = 0; i < 16; i++) setPin(cfg.data_gpio_nums[i], PINS[i]);
    cfg.flags.fb_in_psram = 1;

    if (esp_lcd_new_rgb_panel(&cfg, &panel_) != ESP_OK) return false;
    if (esp_lcd_panel_reset(panel_) != ESP_OK) return false;
    if (esp_lcd_panel_init(panel_) != ESP_OK) return false;
    return true;
  }

  void backlight(bool on) { setExio(EX_BACKLIGHT, on); }

  // buf: W*H 크기의 16비트 프레임 전체
  void pushFull(const uint16_t* buf) {
    if (panel_) esp_lcd_panel_draw_bitmap(panel_, 0, 0, W, H, buf);
  }
  // buf(프레임 전체) 중 일부 영역만 화면에 반영
  void pushRect(const uint16_t* buf, int x, int y, int w, int h) {
    if (!panel_) return;
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > W) w = W - x;
    if (y + h > H) h = H - y;
    if (w <= 0 || h <= 0) return;
    for (int yy = y; yy < y + h; yy++) esp_lcd_panel_draw_bitmap(panel_, x, yy, x + w, yy + 1, buf + yy * W + x);
  }

  // 터치 중이면 true와 좌표
  bool getTouch(uint16_t* x, uint16_t* y) {
    if (!touchFound) return false;
    uint8_t st = 0;
    if (!gtRead(0x814E, &st, 1)) return false;
    uint32_t now = millis();
    if (st & 0x80) {  // 새 데이터
      uint8_t n = st & 0x0F;
      if (n > 0 && n <= 5) {
        uint8_t d[4];
        if (gtRead(0x8150, d, 4)) {
          int tx = d[0] | (d[1] << 8), ty = d[2] | (d[3] << 8);
          if (tx >= W) tx = W - 1;
          if (ty >= H) ty = H - 1;
          tx_ = (uint16_t)tx;
          ty_ = (uint16_t)ty;
          down_ = true;
        }
      } else {
        down_ = false;
      }
      gtWrite(0x814E, 0);
      last_ = now;
    } else if (down_ && now - last_ > 80) {
      down_ = false;  // 한동안 새 데이터가 없으면 뗀 것으로 봄
    }
    if (down_) { *x = tx_; *y = ty_; }
    return down_;
  }

 private:
  template <class T> static void setPin(T& dst, int v) { dst = (T)v; }  // SDK 버전에 따라 핀 자료형이 달라도 동작
  static const int PIN_SDA = 8, PIN_SCL = 9, PIN_TP_INT = 4;
  static const uint8_t EX_TP_RST = 1 << 1, EX_BACKLIGHT = 1 << 2, EX_LCD_RST = 1 << 3, EX_SD_CS = 1 << 4;
  esp_lcd_panel_handle_t panel_ = nullptr;
  uint8_t exio_ = 0, gtAddr_ = 0x5D;
  bool down_ = false;
  uint16_t tx_ = 0, ty_ = 0;
  uint32_t last_ = 0;

  void writeExio() {
    Wire.beginTransmission(0x38);
    Wire.write(exio_);
    Wire.endTransmission();
  }
  void setExio(uint8_t bit, bool on) {
    if (on) exio_ |= bit;
    else exio_ &= (uint8_t)~bit;
    writeExio();
  }
  bool gtRead(uint16_t reg, uint8_t* buf, uint8_t len) {
    Wire.beginTransmission(gtAddr_);
    Wire.write((uint8_t)(reg >> 8));
    Wire.write((uint8_t)(reg & 0xFF));
    if (Wire.endTransmission(false) != 0) return false;
    if (Wire.requestFrom((int)gtAddr_, (int)len) != (int)len) return false;
    for (uint8_t i = 0; i < len; i++) buf[i] = (uint8_t)Wire.read();
    return true;
  }
  void gtWrite(uint16_t reg, uint8_t v) {
    Wire.beginTransmission(gtAddr_);
    Wire.write((uint8_t)(reg >> 8));
    Wire.write((uint8_t)(reg & 0xFF));
    Wire.write(v);
    Wire.endTransmission();
  }
};
