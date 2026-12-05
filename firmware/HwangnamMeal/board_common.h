// 두 보드가 함께 쓰는 부품: RGB 화면(바운스 버퍼)과 GT911 터치
//
// RGB 방식 화면은 Wi-Fi·PSRAM 접근과 겹치면 좌우로 흔들릴 수 있어,
// ESP-IDF의 RGB 패널 드라이버를 "바운스 버퍼" 방식으로 직접 사용합니다. (arduino-esp32 3.x 이상)
#pragma once
#include <Arduino.h>
#include <Wire.h>
#include "esp_idf_version.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_rgb.h"

struct RgbTiming {
  uint32_t pclkHz;
  int hpw, hbp, hfp, vpw, vbp, vfp;
  bool pclkActiveNeg;
};

class RgbPanel {
 public:
  // pins: 데이터 핀 16개. 그리기 버퍼(LovyanGFX 스프라이트)는 RGB565의 상위 바이트가 먼저 오므로
  //       [G3 G4 G5 R0 R1 R2 R3 R4, B0 B1 B2 B3 B4 G0 G1 G2] 순서로 넘겨 변환 없이 내보냄.
  bool begin(int w, int h, const RgbTiming& t, int hsync, int vsync, int de, int pclk, const int* pins, int bounceLines) {
    w_ = w;
    h_ = h;
    esp_lcd_rgb_panel_config_t cfg = {};
    cfg.clk_src = LCD_CLK_SRC_DEFAULT;
    cfg.timings.pclk_hz = t.pclkHz;
    cfg.timings.h_res = w;
    cfg.timings.v_res = h;
    cfg.timings.hsync_pulse_width = t.hpw;
    cfg.timings.hsync_back_porch = t.hbp;
    cfg.timings.hsync_front_porch = t.hfp;
    cfg.timings.vsync_pulse_width = t.vpw;
    cfg.timings.vsync_back_porch = t.vbp;
    cfg.timings.vsync_front_porch = t.vfp;
    cfg.timings.flags.pclk_active_neg = t.pclkActiveNeg ? 1 : 0;
    cfg.data_width = 16;
    cfg.bits_per_pixel = 16;
    cfg.num_fbs = 2;  // 화면 버퍼 2장: 다 그린 뒤 화면 주기에 맞춰 바꿔 끼움 (이전·현재 화면이 섞여 보이지 않게)
    cfg.bounce_buffer_size_px = w * bounceLines;  // 흔들림 방지의 핵심. 클수록 Wi-Fi 등에 밀려도 줄이 깨지지 않음 (w*h의 약수여야 함)
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 3, 0)
    cfg.dma_burst_size = 64;
#else
    cfg.sram_trans_align = 4;
    cfg.psram_trans_align = 64;
#endif
    setPin(cfg.hsync_gpio_num, hsync);
    setPin(cfg.vsync_gpio_num, vsync);
    setPin(cfg.de_gpio_num, de);
    setPin(cfg.pclk_gpio_num, pclk);
    setPin(cfg.disp_gpio_num, -1);
    for (int i = 0; i < 16; i++) setPin(cfg.data_gpio_nums[i], pins[i]);
    cfg.flags.fb_in_psram = 1;
    if (esp_lcd_new_rgb_panel(&cfg, &panel_) != ESP_OK) return false;
    if (esp_lcd_panel_reset(panel_) != ESP_OK) return false;
    if (esp_lcd_panel_init(panel_) != ESP_OK) return false;
    void *a = nullptr, *b = nullptr;
    if (esp_lcd_rgb_panel_get_frame_buffer(panel_, 2, &a, &b) == ESP_OK && a && b) {
      fb_[0] = (uint16_t*)a;
      fb_[1] = (uint16_t*)b;
      back_ = 1;
    }
    return true;
  }
  // 화면 전송이 밀려 그림이 어긋났을 때 다음 화면 주기에 맞춰 다시 시작 (정상일 때는 영향 없음)
  void resync() {
    if (panel_) esp_lcd_rgb_panel_restart(panel_);
  }
  // buf: w*h 크기의 16비트 프레임 전체
  void pushFull(const uint16_t* buf) {
    if (!panel_) return;
    if (!fb_[0]) { esp_lcd_panel_draw_bitmap(panel_, 0, 0, w_, h_, buf); return; }
    memcpy(fb_[back_], buf, (size_t)w_ * h_ * 2);                          // 보이지 않는 쪽에 그리고
    esp_lcd_panel_draw_bitmap(panel_, 0, 0, w_, h_, fb_[back_]);           // 다음 화면 주기에 바꿔 끼움
    back_ ^= 1;
  }
  // buf(프레임 전체) 중 일부 영역만 화면에 반영
  void pushRect(const uint16_t* buf, int x, int y, int w, int h) {
    if (!panel_) return;
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > w_) w = w_ - x;
    if (y + h > h_) h = h_ - y;
    if (w <= 0 || h <= 0) return;
    if (fb_[0]) {  // 두 버퍼에 모두 반영해 내용이 어긋나지 않게 함
      for (int k = 0; k < 2; k++)
        for (int yy = y; yy < y + h; yy++) memcpy(fb_[k] + yy * w_ + x, buf + yy * w_ + x, (size_t)w * 2);
      return;
    }
    for (int yy = y; yy < y + h; yy++) esp_lcd_panel_draw_bitmap(panel_, x, yy, x + w, yy + 1, buf + yy * w_ + x);
  }

 private:
  template <class T> static void setPin(T& dst, int v) { dst = (T)v; }  // SDK 버전에 따라 핀 자료형이 달라도 동작
  esp_lcd_panel_handle_t panel_ = nullptr;
  uint16_t* fb_[2] = {nullptr, nullptr};
  int back_ = 0;
  int w_ = 0, h_ = 0;
};

// GT911 정전식 터치 (Wire가 이미 시작되어 있어야 함)
class Gt911 {
 public:
  bool found = false;
  bool begin(int w, int h) {
    w_ = w;
    h_ = h;
    for (uint8_t a : {(uint8_t)0x5D, (uint8_t)0x14}) {
      Wire.beginTransmission(a);
      if (Wire.endTransmission() == 0) { addr_ = a; found = true; break; }
    }
    return found;
  }
  // 터치 중이면 true와 좌표
  bool read(uint16_t* x, uint16_t* y) {
    if (!found) return false;
    uint8_t st = 0;
    if (!rd(0x814E, &st, 1)) return false;
    uint32_t now = millis();
    if (st & 0x80) {  // 새 데이터
      uint8_t n = st & 0x0F;
      if (n > 0 && n <= 5) {
        uint8_t d[4];
        if (rd(0x8150, d, 4)) {
          int tx = d[0] | (d[1] << 8), ty = d[2] | (d[3] << 8);
          if (tx >= w_) tx = w_ - 1;
          if (ty >= h_) ty = h_ - 1;
          tx_ = (uint16_t)tx;
          ty_ = (uint16_t)ty;
          down_ = true;
        }
      } else {
        down_ = false;
      }
      wr(0x814E, 0);
      last_ = now;
    } else if (down_ && now - last_ > 80) {
      down_ = false;  // 한동안 새 데이터가 없으면 뗀 것으로 봄
    }
    if (down_) { *x = tx_; *y = ty_; }
    return down_;
  }

 private:
  uint8_t addr_ = 0x5D;
  int w_ = 0, h_ = 0;
  bool down_ = false;
  uint16_t tx_ = 0, ty_ = 0;
  uint32_t last_ = 0;
  bool rd(uint16_t reg, uint8_t* buf, uint8_t len) {
    Wire.beginTransmission(addr_);
    Wire.write((uint8_t)(reg >> 8));
    Wire.write((uint8_t)(reg & 0xFF));
    if (Wire.endTransmission(false) != 0) return false;
    if (Wire.requestFrom((int)addr_, (int)len) != (int)len) return false;
    for (uint8_t i = 0; i < len; i++) buf[i] = (uint8_t)Wire.read();
    return true;
  }
  void wr(uint16_t reg, uint8_t v) {
    Wire.beginTransmission(addr_);
    Wire.write((uint8_t)(reg >> 8));
    Wire.write((uint8_t)(reg & 0xFF));
    Wire.write(v);
    Wire.endTransmission();
  }
};
