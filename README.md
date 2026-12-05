# 황남초 급식 디스플레이 🍚

ESP32-S3 터치 디스플레이 두 종류(Waveshare ESP32-S3-Touch-LCD-7 7인치 800×480, ESP32-4848S040 4인치 480×480)에
황남초등학교 급식을 NEIS에서 받아 화려하게 보여 주는 펌웨어와, **브라우저에서 USB로 바로 설치하는 웹사이트**입니다.

- 설치 사이트: GitHub Pages (`https://<계정>.github.io/<저장소>/`) — 크롬/엣지(PC)
- 설치 후 사이트의 **Connect to Wi-Fi**로 Wi-Fi 입력 (Improv Serial)

## 기능
- **급식**: NEIS 급식, 좌우로 밀어 다음 날 보기. 화면을 톡 누르면 메뉴.
- **오늘 일정**: 구글 달력(Apps Script 웹 앱 주소를 기기에 저장). 코드는 설치 사이트 안내 참고.
- **타이머 / 발표 뽑기**: Wi-Fi 없이도 동작.
- **바로가기**: 누르면 USB 시리얼로 `@OPEN <주소>` 줄을 보내고 QR 코드를 표시. PC에서 `site/pc.html`(PC 연결 페이지)을 열어 두면 새 탭으로 열림.
- **설정**: 설정 화면이 켜져 있는 동안만 기기가 웹페이지를 제공(화면의 4자리 비밀번호 필요). 달력 주소·학생 명단·바로가기는 기기 NVS에만 저장되고 저장소에는 들어가지 않음.

- **오늘의 뉴스**: RSS에서 제목을 받아 표시(기본: 구글 뉴스 한국 주요 뉴스, 설정에서 변경 가능). 누르면 PC에서 기사 열기 + QR.
- **풍선 팡팡**: 터치 게임. 최고 점수는 기기에 저장.
- **액자 / 무드등**: 설정 웹페이지의 [사진 액자 · 무드등 설정]에서 사진을 올리면(브라우저가 화면 크기로 줄여 기기 내부 저장소에 보관, 최대 100장) 정한 간격으로 페이드 인/아웃. 밤(기본 21시~6시)에는 전구색·노을·오로라·달빛 무드등으로 자동 전환. 가만히 두면 자동으로 액자 시작 옵션.

## 보드 선택
기본은 7인치입니다. 4인치는 `-DBOARD_SQUARE4` 로 빌드합니다(`--build-property compiler.cpp.extra_flags=-DBOARD_SQUARE4=1`).
화면 배치는 `ui_wide.h`/`apps_wide.h`(7인치)와 `ui_square.h`/`apps_square.h`(4인치)로 나뉘고, 메뉴·뉴스(`extras.h`)와 게임(`game.h`)은 화면 크기에 맞춰 함께 씁니다.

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
arduino-cli core install esp32:esp32@3.2.1
arduino-cli lib install "LovyanGFX@1.2.7" "ArduinoJson@7.2.1"
arduino-cli compile --fqbn esp32:esp32:esp32s3:PSRAM=opi,FlashMode=qio,FlashSize=16M \
  --build-property upload.maximum_size=8388608 firmware/HwangnamMeal
```
펌웨어가 3MB를 넘어 `partitions.csv`(앱 8MB)를 사용합니다.

데이터: NEIS 교육정보 개방 포털 · 글꼴: Pretendard (SIL OFL 1.1)

## 화면 흔들림 방지
RGB 방식 화면은 Wi-Fi·PSRAM 접근과 겹치면 좌우로 흔들릴 수 있어, `board.h`에서 ESP-IDF RGB 패널 드라이버를 바운스 버퍼 방식으로 직접 씁니다(arduino-esp32 3.x 필요). 그리기는 LovyanGFX 스프라이트만 사용합니다.
PC와는 보드의 **UART** USB-C 단자로 연결합니다(설치, Wi-Fi 설정, 바로가기 열기).
