// 보드에 맞는 화면 배치를 고릅니다.
//   BOARD_SQUARE4 정의 → 4인치 480x480 (ESP32-4848S040)
//   정의 없음        → 7인치 800x480 (Waveshare ESP32-S3-Touch-LCD-7)
#pragma once
#ifdef BOARD_SQUARE4
#include "ui_square.h"
#else
#include "ui_wide.h"
#endif
