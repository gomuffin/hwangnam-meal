// 설정 웹페이지 (디스플레이의 [설정] 화면이 켜져 있을 때 같은 Wi-Fi에서 접속)
#pragma once

static const char PAGE_HEAD[] = R"HTML(<!DOCTYPE html><html lang="ko"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>급식 디스플레이 설정</title>
<style>
body{margin:0;background:#140b24;color:#fff;font-family:system-ui,'Malgun Gothic',sans-serif;line-height:1.6}
.w{max-width:640px;margin:0 auto;padding:24px 18px 60px}
h1{font-size:24px;margin:0 0 4px}h2{font-size:18px;margin:28px 0 6px;color:#ffd39a}
p{margin:0 0 10px;color:#c9c2d8;font-size:14px}
input,textarea{width:100%;box-sizing:border-box;padding:11px 12px;border-radius:10px;border:1px solid #4a3d66;background:#221536;color:#fff;font-size:15px;font-family:inherit}
textarea{min-height:170px}
.row{display:grid;grid-template-columns:1fr 2fr;gap:8px;margin-bottom:8px}
button{margin-top:26px;width:100%;padding:15px;border:0;border-radius:14px;font-size:17px;font-weight:700;color:#1e0f2e;background:linear-gradient(135deg,#ffd39a,#ff8fa3);cursor:pointer}
.ok{padding:16px;border-radius:14px;background:#123a2e;border:1px solid #2b8a6a}
.bad{padding:16px;border-radius:14px;background:#4a1a22;border:1px solid #a8434f}
a{color:#ffd39a}
</style></head><body><div class="w"><h1>급식 디스플레이 설정</h1>
)HTML";

static const char PAGE_PIN[] = R"HTML(<p>디스플레이 [설정] 화면에 보이는 비밀번호 4자리를 입력해 주세요.</p>
<form method="get" action="/"><input name="pin" inputmode="numeric" maxlength="4" autofocus placeholder="비밀번호 4자리">
<button>들어가기</button></form>
)HTML";

static const char PAGE_FORM[] = R"HTML(<form method="post" action="/save" accept-charset="utf-8">
<input type="hidden" name="pin" id="pin">
<h2>구글 달력</h2>
<p>설치 사이트의 안내대로 만든 Apps Script 웹 앱 주소(https://script.google.com/macros/s/.../exec)를 붙여 넣으세요. 비워 두면 일정 기능을 쓰지 않습니다.</p>
<input name="cal" id="cal" placeholder="https://script.google.com/macros/s/.../exec">
<h2>뉴스</h2>
<p>뉴스를 받아올 RSS 주소입니다. 비워 두면 기본값(연합뉴스 최신 기사)을 씁니다. 다른 언론사의 RSS 주소로 바꿀 수 있습니다. 구글 뉴스 주소는 제목만 볼 수 있고 본문은 PC에서 열립니다.</p>
<input name="news" id="news" placeholder="https://www.yna.co.kr/rss/news.xml">
<h2>화면</h2>
<p><label><input type="checkbox" name="inv" id="inv" style="width:auto;margin-right:8px">화면 신호 반전 — 화면에 작은 점이 자글자글 반짝일 때만 켜 보세요. 저장하면 디스플레이가 다시 켜집니다.</label></p>
<h2>발표 뽑기</h2>
<p>학생 수 (이름을 넣지 않았을 때 1번부터 이 번호까지 뽑습니다)</p>
<input name="count" id="count" type="number" min="1" max="60">
<p style="margin-top:12px">학생 이름 (선택) — 한 줄에 한 명씩, 번호 순서대로. 이름을 넣으면 번호와 이름이 함께 나옵니다. 이름은 이 디스플레이에만 저장됩니다.</p>
<textarea name="names" id="names" placeholder="김하늘&#10;이바다&#10;박구름"></textarea>
<h2>바로가기 (최대 6개)</h2>
<p>버튼 이름과 주소를 넣으세요. 디스플레이에서 누르면 USB로 연결된 PC에서 열리고 QR 코드도 표시됩니다.</p>
<div id="links"></div>
<button>저장하기</button></form>
<script>
const C = /*CFG*/;
document.getElementById('pin').value = C.pin;
document.getElementById('cal').value = C.cal;
document.getElementById('news').value = C.news;
document.getElementById('inv').checked = !!C.inv;
document.getElementById('count').value = C.count;
document.getElementById('names').value = C.names;
const box = document.getElementById('links');
for (let i = 0; i < 6; i++) {
  const l = C.links[i] || {n: '', u: ''};
  const row = document.createElement('div'); row.className = 'row';
  const a = document.createElement('input'); a.name = 'ln' + i; a.placeholder = '이름'; a.value = l.n; a.maxLength = 20;
  const b = document.createElement('input'); b.name = 'lu' + i; b.placeholder = 'https://'; b.value = l.u; b.maxLength = 200;
  row.append(a, b); box.append(row);
}
</script>
)HTML";

static const char PAGE_SAVED[] = R"HTML(<div class="ok">저장했어요. 디스플레이에 바로 적용됩니다.</div>
<p style="margin-top:16px"><a href="javascript:history.back()">← 돌아가기</a></p>
)HTML";

static const char PAGE_BAD[] = R"HTML(<div class="bad">비밀번호가 맞지 않아요. 디스플레이 [설정] 화면의 4자리 숫자를 다시 확인해 주세요.</div>
<p style="margin-top:16px"><a href="/">← 다시 입력</a></p>
)HTML";

static const char PAGE_TAIL[] = "</div></body></html>";
