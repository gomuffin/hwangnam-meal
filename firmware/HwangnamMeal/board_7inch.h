// Waveshare ESP32-S3-Touch-LCD-7 (800x480 RGB, GT911 터치, CH422G IO 확장칩)
#pragma once
#include "board_common.h"

class Board {
 public:
  static const int W = 800, H = 480;
  static const bool HAS_SPK = false;
  static const bool CAN_DIM = false;  // 백라이트는 켜고 끄기만 가능
  const char* name() const { return "Hwangnam Meal Display 7"; }
  bool touchFound = false;

  bool begin(bool pclkInvert, uint32_t = 0) {
    Wire.begin(8, 9, 400000);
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
    touchFound = touch_.begin(W, H);

    //   기본 순서: B3 B4 B5 B6 B7 G2 G3 G4 | G5 G6 G7 R3 R4 R5 R6 R7  → 8개씩 맞바꿔 넘김
    static const int PINS[16] = {48, 47, 21, 1, 2, 42, 41, 40, 14, 38, 18, 17, 10, 39, 0, 45};
    RgbTiming t = {16000000, 4, 8, 8, 4, 8, 8, !pclkInvert};
    return panel_.begin(W, H, t, 46, 3, 5, 7, PINS, 20);
  }
  void setBrightness(uint8_t v) { setExio(EX_BACKLIGHT, v > 0); }
  void resync() { panel_.resync(); }
  void pushFull(const uint16_t* buf) { panel_.pushFull(buf); }
  void pushRect(const uint16_t* buf, int x, int y, int w, int h) { panel_.pushRect(buf, x, y, w, h); }
  bool getTouch(uint16_t* x, uint16_t* y) { return touch_.read(x, y); }

 private:
  static const int PIN_TP_INT = 4;
  static const uint8_t EX_TP_RST = 1 << 1, EX_BACKLIGHT = 1 << 2, EX_LCD_RST = 1 << 3, EX_SD_CS = 1 << 4;
  RgbPanel panel_;
  Gt911 touch_;
  uint8_t exio_ = 0;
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
};
