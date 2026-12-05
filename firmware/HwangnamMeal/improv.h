// Improv Wi-Fi Serial 프로토콜 (https://www.improv-wifi.com/serial/)
// 웹 설치 사이트(ESP Web Tools)에서 USB로 바로 Wi-Fi 정보를 넣을 수 있게 해 줍니다.
#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <functional>
#include <vector>

class ImprovSerial {
 public:
  enum : uint8_t { TYPE_STATE = 1, TYPE_ERROR = 2, TYPE_RPC = 3, TYPE_RPC_RESULT = 4 };
  enum : uint8_t { STATE_READY = 2, STATE_PROVISIONING = 3, STATE_PROVISIONED = 4 };
  enum : uint8_t { ERR_NONE = 0, ERR_INVALID = 1, ERR_UNKNOWN_CMD = 2, ERR_CONNECT = 3 };
  enum : uint8_t { CMD_WIFI = 1, CMD_STATE = 2, CMD_INFO = 3, CMD_SCAN = 4 };

  std::function<bool(const String&, const String&)> onWifi;
  std::function<bool()> isConnected;
  const char* fwName = "HwangnamMeal";
  const char* fwVersion = "1.0.0";
  const char* chip = "ESP32-S3";
  const char* deviceName = "Hwangnam Meal Display 7";

  void begin(Stream* s) { io_ = s; }
  void loop() {
    if (!io_) return;
    int guard = 512;
    while (io_->available() && guard-- > 0) feed((uint8_t)io_->read());
  }

 private:
  Stream* io_ = nullptr;
  uint8_t buf_[300];
  size_t pos_ = 0;

  void feed(uint8_t b) {
    static const char H[] = "IMPROV";
    if (pos_ < 6) {
      if (b == (uint8_t)H[pos_]) buf_[pos_++] = b;
      else pos_ = (b == 'I') ? (buf_[0] = b, 1) : 0;
      return;
    }
    buf_[pos_++] = b;
    if (pos_ >= 9) {
      size_t need = 9 + (size_t)buf_[8] + 1;
      if (pos_ == need) {
        uint8_t cs = 0;
        for (size_t i = 0; i < need - 1; i++) cs += buf_[i];
        if (cs == buf_[need - 1] && buf_[6] == 1) handle(buf_[7], buf_ + 9, buf_[8]);
        else sendError(ERR_INVALID);
        pos_ = 0;
      }
    }
    if (pos_ >= sizeof(buf_)) pos_ = 0;
  }

  void sendPacket(uint8_t type, const uint8_t* data, uint8_t len) {
    uint8_t hdr[9] = {'I', 'M', 'P', 'R', 'O', 'V', 1, type, len};
    uint8_t cs = 0;
    for (int i = 0; i < 9; i++) cs += hdr[i];
    for (int i = 0; i < len; i++) cs += data[i];
    io_->write(hdr, 9);
    if (len) io_->write(data, len);
    io_->write(cs);
    io_->write((uint8_t)'\n');
    io_->flush();
  }
  void sendState(uint8_t s) { sendPacket(TYPE_STATE, &s, 1); }
  void sendError(uint8_t e) { sendPacket(TYPE_ERROR, &e, 1); }
  void sendResult(uint8_t cmd, const std::vector<String>& strs) {
    uint8_t d[250];
    size_t p = 2;
    d[0] = cmd;
    for (auto& s : strs) {
      size_t l = s.length();
      if (p + 1 + l > sizeof(d)) break;
      d[p++] = (uint8_t)l;
      memcpy(d + p, s.c_str(), l);
      p += l;
    }
    d[1] = (uint8_t)(p - 2);
    sendPacket(TYPE_RPC_RESULT, d, (uint8_t)p);
  }
  static String str(const uint8_t* p, uint8_t len) {
    char t[100];
    if (len > 99) len = 99;
    memcpy(t, p, len);
    t[len] = 0;
    return String(t);
  }

  void handle(uint8_t type, const uint8_t* d, uint8_t len) {
    if (type != TYPE_RPC || len < 2) return;
    uint8_t cmd = d[0];
    const uint8_t* pl = d + 2;
    uint8_t dl = d[1];
    switch (cmd) {
      case CMD_STATE:
        if (isConnected && isConnected()) {
          sendState(STATE_PROVISIONED);
          sendResult(CMD_STATE, {});
        } else {
          sendState(STATE_READY);
        }
        break;
      case CMD_INFO:
        sendResult(CMD_INFO, {String(fwName), String(fwVersion), String(chip), String(deviceName)});
        break;
      case CMD_SCAN: {
        int n = WiFi.scanNetworks(false, false);
        std::vector<String> seen;
        for (int i = 0; i < n && i < 30; i++) {
          String ssid = WiFi.SSID(i);
          if (ssid.length() == 0) continue;
          bool dup = false;
          for (auto& s : seen) if (s == ssid) dup = true;
          if (dup) continue;
          seen.push_back(ssid);
          sendResult(CMD_SCAN, {ssid, String(WiFi.RSSI(i)), WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? String("NO") : String("YES")});
        }
        sendResult(CMD_SCAN, {});
        WiFi.scanDelete();
        break;
      }
      case CMD_WIFI: {
        if (dl < 2) { sendError(ERR_INVALID); return; }
        uint8_t sl = pl[0];
        if (1 + sl + 1 > dl) { sendError(ERR_INVALID); return; }
        String ssid = str(pl + 1, sl);
        uint8_t wl = pl[1 + sl];
        String pass = str(pl + 2 + sl, wl);
        sendState(STATE_PROVISIONING);
        bool ok = onWifi ? onWifi(ssid, pass) : false;
        if (ok) {
          sendState(STATE_PROVISIONED);
          sendResult(CMD_WIFI, {});
        } else {
          sendError(ERR_CONNECT);
          sendState(STATE_READY);
        }
        break;
      }
      default:
        sendError(ERR_UNKNOWN_CMD);
        break;
    }
  }
};
