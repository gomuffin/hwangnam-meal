# 황남초 급식 디스플레이 🍚

ESP32-S3 4인치 86박스 터치 디스플레이(ESP32-4848S040, ST7701S 480×480 + GT911, N16R8)에
황남초등학교 급식을 NEIS에서 받아 화려하게 보여 주는 펌웨어와, **브라우저에서 USB로 바로 설치하는 웹사이트**입니다.

- 설치 사이트: GitHub Pages (`https://<계정>.github.io/<저장소>/`) — 크롬/엣지(PC)
- 설치 후 사이트의 **Connect to Wi-Fi**로 Wi-Fi 입력 (Improv Serial)

## 구조
| 경로 | 내용 |
|---|---|
| `firmware/HwangnamMeal/` | Arduino 스케치 (ui.h 화면, model.h 파서, improv.h Wi-Fi 설정, board.h 핀 설정) |
| `site/` | 설치 페이지 (ESP Web Tools) |
| `tools/make_fonts.py` | Pretendard → LovyanGFX VLW 폰트 배열 생성 |
| `tools/preview/` | PC에서 실제 UI 코드를 돌려 미리보기 이미지 생성 |
| `.github/workflows/build.yml` | 푸시하면 자동 빌드 → 설치 사이트 배포 |

## 처음 한 번 설정
1. 저장소 **Settings → Pages → Source: GitHub Actions** 선택
2. `main`에 푸시하면 Actions가 펌웨어를 빌드하고 사이트를 배포합니다.

## 바꿀 수 있는 값 (`HwangnamMeal.ino`)
- `OFFICE_CODE` / `SCHOOL_CODE` : 학교 (황남초 R10 / 8771108)
- `NEIS_KEY` : NEIS 인증키(선택). 없으면 최대 5일치만 조회합니다.

## 직접 빌드 (arduino-cli)
```bash
arduino-cli core install esp32:esp32@2.0.17
arduino-cli lib install "LovyanGFX@1.1.16" "ArduinoJson@7.2.1"
arduino-cli compile --fqbn esp32:esp32:esp32s3:PSRAM=opi,FlashMode=qio,FlashSize=16M \
  --build-property upload.maximum_size=8388608 firmware/HwangnamMeal
```
펌웨어가 3MB를 넘어 `partitions.csv`(앱 8MB)를 사용합니다.

데이터: NEIS 교육정보 개방 포털 · 글꼴: Pretendard (SIL OFL 1.1)
