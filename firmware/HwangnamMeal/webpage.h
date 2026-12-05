// 설정 웹페이지 (디스플레이의 [설정] 화면이 켜져 있을 때 같은 Wi-Fi에서 접속)
#pragma once

static const char PAGE_HEAD[] = R"HTML(<!DOCTYPE html><html lang="ko"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>급식 디스플레이 설정</title>
<style>
body{margin:0;background:#140b24;color:#fff;font-family:system-ui,'Malgun Gothic',sans-serif;line-height:1.6}
.w{max-width:640px;margin:0 auto;padding:24px 18px 60px}
h1{font-size:24px;margin:0 0 4px}h2{font-size:18px;margin:28px 0 6px;color:#ffd39a}
p{margin:0 0 10px;color:#c9c2d8;font-size:14px}
input,textarea,select{width:100%;box-sizing:border-box;padding:11px 12px;border-radius:10px;border:1px solid #4a3d66;background:#221536;color:#fff;font-size:15px;font-family:inherit}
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

static const char PAGE_FORM[] = R"HTML(<p><a id="pl" href="/photos" style="font-size:17px;font-weight:700">📷 사진 액자 · 무드등 설정 (사진 올리기)</a></p>
<form method="post" action="/save" accept-charset="utf-8">
<input type="hidden" name="pin" id="pin">
<h2>구글 달력</h2>
<p>설치 사이트의 안내대로 만든 Apps Script 웹 앱 주소(https://script.google.com/macros/s/.../exec)를 붙여 넣으세요. 비워 두면 일정 기능을 쓰지 않습니다.</p>
<input name="cal" id="cal" placeholder="https://script.google.com/macros/s/.../exec">
<h2>뉴스</h2>
<p>뉴스를 받아올 RSS 주소입니다. 비워 두면 기본값(연합뉴스 최신 기사)을 씁니다. 다른 언론사의 RSS 주소로 바꿀 수 있습니다. 구글 뉴스 주소는 제목만 볼 수 있고 본문은 PC에서 열립니다.</p>
<input name="news" id="news" placeholder="https://www.yna.co.kr/rss/news.xml">
<h2>날씨 지역</h2>
<p>현재 지역: <b id="wcur"></b></p>
<select id="wsel"><option value="">목록에서 고르기</option></select>
<div class="row" style="grid-template-columns:2fr 1fr;margin-top:8px"><input id="wq" placeholder="목록에 없으면 영어로 검색 (예: Andong)"><button type="button" id="wgo" style="margin:0;padding:10px;font-size:15px">검색</button></div>
<div id="wres"></div>
<input type="hidden" name="wlat" id="wlat"><input type="hidden" name="wlon" id="wlon"><input type="hidden" name="wname" id="wname">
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
document.getElementById('pl').href = '/photos?pin=' + C.pin;
document.getElementById('cal').value = C.cal;
document.getElementById('news').value = C.news;
document.getElementById('inv').checked = !!C.inv;
document.getElementById('count').value = C.count;
document.getElementById('names').value = C.names;
const CITIES = '서울,37.5665,126.978;부산,35.1796,129.0756;대구,35.8714,128.6014;인천,37.4563,126.7052;광주,35.1595,126.8526;대전,36.3504,127.3845;울산,35.5384,129.3114;세종,36.48,127.289;수원,37.2636,127.0286;성남,37.42,127.1265;고양,37.6584,126.832;용인,37.2411,127.1776;창원,35.2279,128.6811;청주,36.6424,127.489;천안,36.8151,127.1139;전주,35.8242,127.148;포항,36.019,129.3435;경주,35.8562,129.2247;구미,36.1195,128.3446;안동,36.5684,128.7294;김천,36.1398,128.1136;영주,36.8057,128.6241;영천,35.9733,128.9386;상주,36.4108,128.159;경산,35.8251,128.7414;문경,36.5867,128.1867;칠곡,35.993,128.401;청도,35.6475,128.734;울진,36.9931,129.4005;영덕,36.415,129.3653;울릉,37.4844,130.9057;춘천,37.8813,127.7298;강릉,37.7519,128.8761;원주,37.3422,127.9202;목포,34.8118,126.3922;여수,34.7604,127.6622;순천,34.9507,127.4872;군산,35.9676,126.7369;제주,33.4996,126.5312';
function setPlace(n, la, lo) {
  document.getElementById('wname').value = n; document.getElementById('wlat').value = la; document.getElementById('wlon').value = lo;
  document.getElementById('wcur').textContent = n + ' (저장하기를 눌러야 적용돼요)';
}
document.getElementById('wname').value = C.wname; document.getElementById('wlat').value = C.wlat; document.getElementById('wlon').value = C.wlon;
document.getElementById('wcur').textContent = C.wname;
const wsel = document.getElementById('wsel');
CITIES.split(';').forEach(t => { const p = t.split(','); const o = document.createElement('option'); o.value = t; o.textContent = p[0]; wsel.append(o); });
wsel.onchange = () => { if (wsel.value) { const p = wsel.value.split(','); setPlace(p[0], p[1], p[2]); } };
document.getElementById('wgo').onclick = async () => {
  const q = document.getElementById('wq').value.trim(), res = document.getElementById('wres'); if (!q) return;
  res.textContent = '검색 중…';
  try {
    const j = await (await fetch('https://geocoding-api.open-meteo.com/v1/search?count=6&language=ko&name=' + encodeURIComponent(q))).json();
    res.textContent = ''; if (!j.results || !j.results.length) { res.textContent = '찾지 못했어요. 영어로 다시 검색해 보세요.'; return; }
    j.results.forEach(r => {
      const b = document.createElement('button'); b.type = 'button';
      b.style.cssText = 'margin:6px 0 0;padding:10px;font-size:14px;background:#3a2a58;color:#fff';
      b.textContent = [r.name, r.admin1, r.country].filter(Boolean).join(', ');
      b.onclick = () => { setPlace(r.name, r.latitude.toFixed(4), r.longitude.toFixed(4)); res.textContent = ''; };
      res.append(b);
    });
  } catch (e) { res.textContent = '검색하지 못했어요. 인터넷 연결을 확인해 주세요.'; }
};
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

// 사진 액자 · 무드등 설정 페이지
static const char PAGE_PHOTOS[] = R"HTML(<p><a href="javascript:history.back()">← 설정으로</a></p>
<h2>사진 올리기</h2>
<p>사진은 화면 크기에 맞춰 자동으로 줄여 저장합니다(한 장에 약 130~200KB). 기기에 최대 100장까지 담을 수 있습니다.</p>
<p><label><input type="radio" name="fit" value="cover" checked style="width:auto"> 화면에 꽉 채우기(가장자리 잘림)</label><br>
<label><input type="radio" name="fit" value="contain" style="width:auto"> 사진 전체 보이기(검은 여백)</label></p>
<div id="drop" style="border:2px dashed #8d7fb3;border-radius:14px;padding:18px;text-align:center;line-height:1.7">
<b>여기에 사진을 끌어다 놓거나, Ctrl+V로 붙여넣으세요</b><br>
<span style="color:#c9c2d8;font-size:14px">화면 캡처·복사한 이미지도 됩니다. 올리면 자동으로 알맞은 크기와 용량으로 줄여 저장합니다.</span><br>
<input type="file" id="files" accept="image/*" multiple style="margin-top:10px">
</div>
<p id="msg" style="margin-top:10px"></p>
<h2>저장된 사진 <span id="cnt" style="color:#c9c2d8;font-size:14px"></span></h2>
<div id="grid" style="display:grid;grid-template-columns:repeat(auto-fill,minmax(110px,1fr));gap:8px"></div>
<button type="button" id="delall" style="background:#4a1a22;color:#fff;margin-top:14px">사진 모두 지우기</button>
<form method="post" action="/fsave" accept-charset="utf-8">
<input type="hidden" name="pin" id="pin">
<h2>액자 설정</h2>
<p>사진 바뀌는 간격</p>
<select name="fi" id="fi"><option value="5">5초</option><option value="10">10초</option><option value="30">30초</option><option value="60">1분</option><option value="180">3분</option><option value="600">10분</option></select>
<p style="margin-top:10px"><label><input type="checkbox" name="fr" id="fr" style="width:auto;margin-right:8px">섞어서 보이기(무작위)</label></p>
<p>가만히 두면 자동으로 액자 시작</p>
<select name="fa" id="fa"><option value="0">자동 시작 안 함</option><option value="1">1분 뒤</option><option value="3">3분 뒤</option><option value="5">5분 뒤</option><option value="10">10분 뒤</option><option value="30">30분 뒤</option></select>
<h2>대기 화면 (데스크 버디)</h2>
<p>가만히 두면 귀여운 눈 캐릭터가 나타나고, 화면을 누르면 급식 화면으로 돌아갑니다.</p>
<select name="bd" id="bd"><option value="0">사용 안 함</option><option value="1">1분 뒤</option><option value="3">3분 뒤</option><option value="5">5분 뒤</option><option value="10">10분 뒤</option><option value="30">30분 뒤</option></select>
<h2>밤 무드등</h2>
<p><label><input type="checkbox" name="na" id="na" style="width:auto;margin-right:8px">밤이 되면 사진 대신 무드등으로 바꾸기(밤에는 가만히 두면 자동으로 켜짐)</label></p>
<div class="row"><select name="ns" id="ns"></select><select name="ne" id="ne"></select></div>
<p>왼쪽: 켜지는 시각 / 오른쪽: 꺼지는 시각</p>
<p>색</p>
<select name="md" id="md"><option value="0">따뜻한 전구색</option><option value="1">노을빛</option><option value="2">오로라(천천히 색이 변함)</option><option value="3">푸른 달빛</option></select>
<p style="margin-top:10px">밝기</p>
<select name="ml" id="ml"><option value="1">아주 어둡게</option><option value="2">어둡게</option><option value="3">보통</option><option value="4">밝게</option><option value="5">아주 밝게</option></select>
<button>저장하기</button></form>
<script>
const C = /*CFG*/;
const $ = id => document.getElementById(id);
$('pin').value = C.pin;
for (const id of ['ns', 'ne']) for (let h = 0; h < 24; h++) { const o = document.createElement('option'); o.value = h; o.textContent = h + '시'; $(id).append(o); }
$('fi').value = C.fi; $('bd').value = C.bd; $('fr').checked = !!C.fr; $('fa').value = C.fa; $('na').checked = !!C.na;
$('ns').value = C.ns; $('ne').value = C.ne; $('md').value = C.md; $('ml').value = C.ml;
const q = '?pin=' + C.pin;
async function list() {
  const r = await (await fetch('/plist' + q)).json();
  $('cnt').textContent = '(' + r.files.length + '장, 남은 공간 ' + (r.free / 1048576).toFixed(1) + 'MB)';
  const g = $('grid'); g.innerHTML = '';
  r.files.forEach(f => {
    const d = document.createElement('div'); d.style.cssText = 'position:relative';
    const i = document.createElement('img'); i.loading = 'lazy'; i.src = '/pimg' + q + '&n=' + encodeURIComponent(f);
    i.style.cssText = 'width:100%;aspect-ratio:1;object-fit:cover;border-radius:8px;background:#221536';
    const b = document.createElement('button'); b.type = 'button'; b.textContent = '✕';
    b.style.cssText = 'position:absolute;top:4px;right:4px;margin:0;width:28px;height:28px;padding:0;border-radius:14px;font-size:14px;background:#000a;color:#fff';
    b.onclick = async () => { await fetch('/pdel' + q + '&n=' + encodeURIComponent(f), {method: 'POST'}); list(); };
    d.append(i, b); g.append(d);
  });
}
const TARGET = C.w * C.h <= 250000 ? 130000 : 200000;  // 사진 한 장 목표 용량(바이트)
async function prep(file, mode) {
  const bm = await createImageBitmap(file, {imageOrientation: 'from-image'});
  const W = C.w, H = C.h, cv = document.createElement('canvas'); cv.width = W; cv.height = H;
  const g = cv.getContext('2d'); g.fillStyle = '#000'; g.fillRect(0, 0, W, H);
  const k = mode === 'cover' ? Math.max(W / bm.width, H / bm.height) : Math.min(W / bm.width, H / bm.height);
  const w = bm.width * k, h = bm.height * k; g.imageSmoothingQuality = 'high';
  g.drawImage(bm, (W - w) / 2, (H - h) / 2, w, h);
  let best = null;
  for (let qv = 0.92; qv >= 0.45; qv -= 0.06) {
    const b = await new Promise(r => cv.toBlob(r, 'image/jpeg', qv));
    if (!b) continue;
    best = b;
    if (b.size <= TARGET) break;
  }
  return best && best.size < 420000 ? best : null;
}
const queue = []; let running = false, okN = 0, totN = 0, seq = 0, inSum = 0, outSum = 0;
async function run() {
  if (running) return; running = true;
  while (queue.length) {
    const f = queue.shift(), mode = document.querySelector('input[name=fit]:checked').value;
    $('msg').textContent = (okN + 1) + ' / ' + totN + ' 줄여서 올리는 중… (창을 닫지 마세요)';
    try {
      const b = await prep(f, mode); if (!b) continue;
      const fd = new FormData(); fd.append('f', b, 'p' + Date.now() + '_' + String(seq++).padStart(3, '0') + '.jpg');
      const r = await fetch('/pup' + q, {method: 'POST', body: fd});
      if (r.ok) { okN++; inSum += f.size; outSum += b.size; }
      else { $('msg').textContent = '저장 공간이 부족하거나 100장을 넘었어요.'; queue.length = 0; break; }
    } catch (e) {}
  }
  running = false;
  if (okN) $('msg').textContent = okN + '장을 올렸어요. (원본 ' + (inSum / 1048576).toFixed(1) + 'MB → ' + (outSum / 1048576).toFixed(1) + 'MB로 줄임)';
  okN = totN = inSum = outSum = 0; list();
}
function add(files) {
  const fs = [...files].filter(f => f.type.startsWith('image/'));
  if (!fs.length) return;
  totN += fs.length; queue.push(...fs); run();
}
$('files').onchange = () => { add($('files').files); $('files').value = ''; };
document.addEventListener('paste', e => add([...(e.clipboardData ? e.clipboardData.files : [])]));
const dz = $('drop');
['dragover', 'dragenter'].forEach(n => dz.addEventListener(n, e => { e.preventDefault(); dz.style.background = '#ffffff18'; }));
['dragleave', 'drop'].forEach(n => dz.addEventListener(n, e => { e.preventDefault(); dz.style.background = ''; }));
dz.addEventListener('drop', e => add(e.dataTransfer.files));
$('delall').onclick = async () => { if (confirm('저장된 사진을 모두 지울까요?')) { await fetch('/pdelall' + q, {method: 'POST'}); list(); } };
list();
</script>
)HTML";
