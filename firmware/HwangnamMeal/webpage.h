// 설정 웹페이지 (디스플레이의 [설정] 화면이 켜져 있을 때 같은 Wi-Fi에서 접속)
#pragma once

static const char PAGE_HEAD[] = R"HTML(<!DOCTYPE html><html lang="ko"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover"><meta name="theme-color" content="#0f0a1c">
<title>황남초 디스플레이 설정</title>
<style>
:root{--bg:#0f0a1c;--line:#31275a;--tx:#f4f0ff;--mu:#a9a1c6;--ac:#ffb86b;--ac2:#ff7aa2;--ok:#3ddc97;--bad:#ff6b7a}
*{box-sizing:border-box}
html{-webkit-text-size-adjust:100%}
body{margin:0;color:var(--tx);font:16px/1.6 'Pretendard','Noto Sans KR','Malgun Gothic',system-ui,sans-serif;min-height:100vh;
background:radial-gradient(1100px 560px at 8% -8%,#2b1a55 0,transparent 60%),radial-gradient(900px 480px at 100% 0,#4a1a45 0,transparent 55%),var(--bg) fixed}
.w{max-width:720px;margin:0 auto;padding:0 16px 130px}
.top{position:sticky;top:0;z-index:5;margin:0 -16px;padding:14px 16px 10px;background:#0f0a1ce6;backdrop-filter:blur(12px);-webkit-backdrop-filter:blur(12px);border-bottom:1px solid var(--line)}
.brand{display:flex;align-items:baseline;justify-content:space-between;gap:10px}
.brand b{font-size:19px;letter-spacing:-.3px}.brand span{font-size:12px;color:var(--mu)}
.tabs{display:flex;gap:6px;margin-top:10px;overflow-x:auto;scrollbar-width:none}
.tabs::-webkit-scrollbar{display:none}
.tabs button{flex:none;border:1px solid var(--line);background:#181030;color:var(--mu);padding:8px 15px;border-radius:999px;font:inherit;font-size:14px;font-weight:600;cursor:pointer;transition:.15s}
.tabs button.on{color:#2a1230;border-color:transparent;background:linear-gradient(135deg,var(--ac),var(--ac2))}
.sec{display:none}.sec.on{display:block;animation:in .25s ease}
@keyframes in{from{opacity:0;transform:translateY(6px)}to{opacity:1;transform:none}}
.card{background:linear-gradient(180deg,#211846,#181230);border:1px solid var(--line);border-radius:20px;padding:18px 18px 20px;margin:16px 0;box-shadow:0 10px 32px #0007}
.card h2{margin:0 0 2px;font-size:17px;letter-spacing:-.2px;display:flex;align-items:center;gap:8px}
.hint{color:var(--mu);font-size:13.5px;margin:2px 0 12px;line-height:1.55}
.f{margin-top:14px}.f>.l{display:block;font-size:13px;color:var(--mu);margin-bottom:6px;font-weight:600}
input,select,textarea{width:100%;padding:12px 14px;border-radius:12px;border:1px solid var(--line);background:#120d26;color:var(--tx);font:inherit;font-size:15px;outline:none;transition:border-color .15s,box-shadow .15s}
input:focus,select:focus,textarea:focus{border-color:var(--ac);box-shadow:0 0 0 3px #ffb86b30}
input::placeholder,textarea::placeholder{color:#6f6790}
textarea{min-height:150px;resize:vertical}
select{appearance:none;-webkit-appearance:none;background-image:linear-gradient(45deg,transparent 50%,#a9a1c6 50%),linear-gradient(135deg,#a9a1c6 50%,transparent 50%);background-position:calc(100% - 20px) 52%,calc(100% - 14px) 52%;background-size:6px 6px;background-repeat:no-repeat;padding-right:36px}
.g2{display:grid;grid-template-columns:1fr 1fr;gap:10px}.g12{display:grid;grid-template-columns:1fr 2fr;gap:10px;margin-bottom:8px}
.tg{display:flex;align-items:center;justify-content:space-between;gap:16px;padding:14px 0 2px;margin-top:12px;border-top:1px solid var(--line)}
.tg b{display:block;font-size:15px}.tg small{display:block;color:var(--mu);font-size:13px;line-height:1.5;margin-top:2px}
.sw{position:relative;width:52px;height:31px;flex:none}
.sw input{position:absolute;inset:0;width:100%;height:100%;margin:0;opacity:0;cursor:pointer;z-index:2;padding:0}
.sw i{position:absolute;inset:0;border-radius:16px;background:#3a2f5e;transition:.2s}
.sw i:after{content:"";position:absolute;left:3px;top:3px;width:25px;height:25px;border-radius:50%;background:#fff;box-shadow:0 2px 6px #0006;transition:.2s}
.sw input:checked+i{background:linear-gradient(135deg,var(--ac),var(--ac2))}
.sw input:checked+i:after{transform:translateX(21px)}
.btn{border:0;border-radius:12px;padding:12px 16px;font:inherit;font-size:15px;font-weight:700;color:var(--tx);background:#2d2352;cursor:pointer;transition:.15s}
.btn:active{transform:scale(.98)}.btn[disabled]{opacity:.45;cursor:default}
.btn.pri{color:#2a1230;background:linear-gradient(135deg,var(--ac),var(--ac2))}
.btn.dg{background:#4a1a2a}.btn.sm{padding:9px 14px;font-size:14px}
.row{display:flex;gap:8px}.row>input{flex:1}
.res{display:flex;flex-direction:column;gap:6px;margin-top:8px}.res .btn{text-align:left;font-weight:500}
.cur{display:inline-block;margin-top:2px;padding:4px 12px;border-radius:999px;background:#2d2352;font-size:14px;font-weight:700;color:var(--ac)}
.seg{display:flex;background:#120d26;border:1px solid var(--line);border-radius:12px;padding:3px;gap:3px}
.seg label{flex:1;text-align:center;padding:9px 6px;border-radius:9px;font-size:14px;font-weight:600;color:var(--mu);cursor:pointer;position:relative}
.seg input{position:absolute;opacity:0;inset:0;width:100%;height:100%;margin:0;cursor:pointer}
.seg label:has(input:checked){background:linear-gradient(135deg,var(--ac),var(--ac2));color:#2a1230}
.drop{border:2px dashed #5b4a96;border-radius:16px;padding:22px 14px;text-align:center;background:#120d2699;transition:.15s}
.drop.on{border-color:var(--ac);background:#ffb86b14}
.drop b{display:block;font-size:15px}.drop span{display:block;color:var(--mu);font-size:13px;margin:4px 0 12px}
.bar{height:6px;border-radius:3px;background:#120d26;margin-top:12px;overflow:hidden;display:none}.bar i{display:block;height:100%;width:0;background:linear-gradient(90deg,var(--ac),var(--ac2));transition:width .2s}
.msg{min-height:22px;margin-top:8px;font-size:14px;color:var(--mu)}
.grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(104px,1fr));gap:10px}
.ph{position:relative;aspect-ratio:1;border-radius:12px;overflow:hidden;background:#120d26;border:1px solid var(--line)}
.ph img{width:100%;height:100%;object-fit:cover;display:block}
.ph button{position:absolute;top:6px;right:6px;width:28px;height:28px;border:0;border-radius:50%;background:#000a;color:#fff;font-size:13px;cursor:pointer}
.empty{grid-column:1/-1;text-align:center;color:var(--mu);font-size:14px;padding:18px 0}
.moodsw{height:46px;border-radius:12px;margin-top:12px;border:1px solid var(--line);transition:background .3s}
.kv{display:grid;grid-template-columns:92px 1fr;gap:6px 12px;font-size:14px}.kv dt{color:var(--mu)}.kv dd{margin:0;word-break:break-all}
.sv{position:fixed;left:0;right:0;bottom:0;z-index:6;padding:26px 16px calc(14px + env(safe-area-inset-bottom));background:linear-gradient(#0f0a1c00,#0f0a1cf2 45%)}
.sv .in{max-width:720px;margin:0 auto;display:flex;align-items:center;gap:14px}
.sv .st{flex:1;font-size:13.5px;color:var(--mu)}.sv .st.d{color:var(--ac)}
.sv .btn{min-width:130px;padding:14px 18px}
.toast{position:fixed;left:50%;bottom:96px;z-index:9;max-width:90vw;transform:translate(-50%,14px);opacity:0;pointer-events:none;padding:12px 18px;border-radius:14px;background:#241a48;border:1px solid var(--line);box-shadow:0 10px 30px #000a;font-size:14.5px;transition:.25s}
.toast.on{opacity:1;transform:translate(-50%,0)}.toast.ok{border-color:var(--ok)}.toast.bad{border-color:var(--bad)}
.pinbox{max-width:360px;margin:12vh auto 0;text-align:center}
.pinbox h1{font-size:24px;margin:0 0 6px;letter-spacing:-.4px}
.pinbox input{font-size:30px;text-align:center;letter-spacing:.5em;padding:14px 0 14px .5em;margin-top:6px}
.alert{margin:12vh auto 0;max-width:420px;padding:18px;border-radius:16px;background:#3a1622;border:1px solid #8a3446;text-align:center}
a{color:var(--ac)}
</style></head><body><div class="w">
)HTML";

static const char PAGE_PIN[] = R"HTML(<div class="pinbox"><h1>황남초 디스플레이</h1>
<p class="hint">디스플레이 [설정] 화면에 보이는<br>비밀번호 4자리를 입력해 주세요.</p>
<form method="get" action="/"><input name="pin" inputmode="numeric" maxlength="4" autofocus placeholder="••••" autocomplete="off">
<button class="btn pri" style="width:100%;margin-top:16px;padding:14px">들어가기</button></form></div>
)HTML";

static const char PAGE_FORM[] = R"HTML(<header class="top"><div class="brand"><b>황남초 디스플레이 설정</b><span id="ver"></span></div>
<nav class="tabs" id="tabs"><button data-t="basic" class="on">기본</button><button data-t="frame">액자 · 무드등</button><button data-t="class">수업 도구</button><button data-t="screen">화면 · 정보</button></nav></header>
<form id="f" onsubmit="return false">
<section class="sec on" id="s-basic">
<div class="card"><h2>📅 구글 달력</h2>
<p class="hint">설치 사이트의 안내대로 만든 Apps Script 웹 앱 주소를 붙여 넣으세요. 비워 두면 일정 기능을 쓰지 않습니다.</p>
<input name="cal" id="cal" placeholder="https://script.google.com/macros/s/.../exec"></div>
<div class="card"><h2>🗒️ 노션 연동</h2>
<p class="hint">설치 사이트의 [노션 연동 안내]대로 만든 토큰과 데이터베이스 주소를 넣으세요. 데이터베이스 하나로 오늘·내일·주간 일정과 완료 체크, 우선순위, 상세내용, 사진까지 일정 메뉴에서 봅니다. 넣으면 구글 달력 대신 노션 일정을 씁니다.</p>
<input name="ntok" id="ntok" type="password" placeholder="노션 토큰 (이미 저장됨: 비워 두면 유지, - 입력 시 삭제)" autocomplete="off" style="margin-bottom:8px">
<input name="ndb" id="ndb" placeholder="일정 데이터베이스 주소">
</div>
<div class="card"><h2>📰 뉴스</h2>
<p class="hint">뉴스를 받아올 RSS 주소입니다. 비워 두면 연합뉴스 최신 기사를 씁니다. 구글 뉴스 주소는 제목만 볼 수 있고 본문은 PC에서 열립니다.</p>
<input name="news" id="news" placeholder="https://www.yna.co.kr/rss/news.xml"></div>
<div class="card"><h2>🌤️ 날씨 지역</h2>
<p class="hint">날씨 메뉴에서 보여 줄 지역입니다.</p>
<span class="cur" id="wcur"></span>
<div class="f"><span class="l">목록에서 고르기</span><select id="wsel"><option value="">지역 선택…</option></select></div>
<div class="f"><span class="l">목록에 없으면 영어로 검색 (예: Andong)</span><div class="row"><input id="wq" placeholder="도시 이름"><button type="button" class="btn sm" id="wgo">검색</button></div></div>
<div class="res" id="wres"></div>
<input type="hidden" name="wlat" id="wlat"><input type="hidden" name="wlon" id="wlon"><input type="hidden" name="wname" id="wname"></div>
</section>
<section class="sec" id="s-frame">
<div class="card"><h2>🖼️ 사진 올리기</h2>
<p class="hint">사진은 화면 크기에 맞춰 자동으로 줄여 저장합니다(한 장에 약 130~200KB). 기기에 최대 100장까지 담을 수 있습니다.</p>
<div class="seg"><label><input type="radio" name="fit" value="cover" checked>화면 꽉 채우기</label><label><input type="radio" name="fit" value="contain">사진 전체 보이기</label></div>
<div class="drop" id="drop" style="margin-top:12px"><b>여기에 사진을 끌어다 놓거나 Ctrl+V로 붙여넣기</b><span>화면 캡처·복사한 이미지도 됩니다</span><button type="button" class="btn pri sm" id="pick">사진 고르기</button><input type="file" id="files" accept="image/*" multiple hidden></div>
<div class="bar" id="bar"><i id="bi"></i></div><div class="msg" id="msg"></div></div>
<div class="card"><h2>저장된 사진 <small id="cnt" style="color:var(--mu);font-weight:500"></small></h2>
<div class="grid" id="grid" style="margin-top:12px"></div>
<button type="button" class="btn dg sm" id="delall" style="margin-top:14px">사진 모두 지우기</button></div>
<div class="card"><h2>⏱️ 액자 설정</h2>
<div class="f"><span class="l">사진이 바뀌는 간격</span><select name="fi" id="fi"><option value="5">5초</option><option value="10">10초</option><option value="30">30초</option><option value="60">1분</option><option value="180">3분</option><option value="600">10분</option></select></div>
<div class="f"><span class="l">가만히 두면 자동으로 액자 시작</span><select name="fa" id="fa"><option value="0">사용 안 함</option><option value="1">1분 뒤</option><option value="3">3분 뒤</option><option value="5">5분 뒤</option><option value="10">10분 뒤</option><option value="30">30분 뒤</option></select></div>
<div class="tg"><div><b>섞어서 보이기</b><small>사진 순서를 무작위로 합니다</small></div><label class="sw"><input type="checkbox" name="fr" id="fr"><i></i></label></div></div>
<div class="card"><h2>🐣 대기 화면 (데스크 버디)</h2>
<p class="hint">어떤 메뉴에서든 가만히 두면 귀여운 눈 캐릭터가 나타나고, 화면을 누르면 첫 화면으로 돌아갑니다. (타이머·게임 중, Wi-Fi 입력 중에는 나오지 않아요)</p>
<select name="bd" id="bd"><option value="0">사용 안 함</option><option value="1">1분 뒤</option><option value="3">3분 뒤</option><option value="5">5분 뒤</option><option value="10">10분 뒤</option><option value="30">30분 뒤</option></select></div>
<div class="card"><h2>🌙 밤 무드등</h2>
<div class="tg" style="border-top:0;margin-top:0;padding-top:4px"><div><b>밤에는 무드등으로</b><small>밤이 되면 사진 대신 무드등이 켜집니다</small></div><label class="sw"><input type="checkbox" name="na" id="na"><i></i></label></div>
<div class="g2 f"><div><span class="l">켜지는 시각</span><select name="ns" id="ns"></select></div><div><span class="l">꺼지는 시각</span><select name="ne" id="ne"></select></div></div>
<div class="g2 f"><div><span class="l">색</span><select name="md" id="md"><option value="4">별빛 (밤하늘)</option><option value="5">✨ 은하수</option><option value="6">라바 램프</option><option value="7">벚꽃 눈</option><option value="8">반딧불 숲</option><option value="9">심해 물결</option><option value="10">모닥불</option><option value="0">따뜻한 전구색</option><option value="1">노을빛</option><option value="2">오로라</option><option value="3">푸른 달빛</option></select></div>
<div><span class="l">밝기</span><select name="ml" id="ml"><option value="1">아주 어둡게</option><option value="2">어둡게</option><option value="3">보통</option><option value="4">밝게</option><option value="5">아주 밝게</option></select></div></div>
<div class="moodsw" id="msw"></div></div>
</section>
<section class="sec" id="s-class">
<div class="card"><h2>🎲 발표 뽑기</h2>
<div class="f" style="margin-top:8px"><span class="l">학생 수 (이름이 없으면 1번부터 이 번호까지 뽑습니다)</span><input name="count" id="count" type="number" min="1" max="60" inputmode="numeric"></div>
<div class="f"><span class="l">학생 이름 (선택) — 한 줄에 한 명씩, 번호 순서대로</span><textarea name="names" id="names" placeholder="김하늘&#10;이바다&#10;박구름"></textarea></div>
<p class="hint" style="margin-top:8px">이름은 이 디스플레이에만 저장되고 인터넷에는 올라가지 않습니다.</p></div>
<div class="card"><h2>🏫 교실: 시간표 · 알림장</h2>
<p class="hint">메뉴의 [교실]에서 쓰입니다. 시간표 화면은 쉬는 시간·수업 끝까지 남은 시간을 세어 줍니다.</p>
<div class="f" style="margin-top:8px"><span class="l">1교시 시작 시각</span><input name="tst" id="tst" type="time"></div>
<div class="f"><span class="l">수업 시간(분) · 쉬는 시간(분) · 4교시 뒤 점심시간(분)</span><div style="display:flex;gap:8px"><input name="tcl" id="tcl" type="number" min="10" max="90"><input name="tbk" id="tbk" type="number" min="0" max="60"><input name="tlu" id="tlu" type="number" min="0" max="120"></div></div>
<div class="f"><span class="l">요일별 시간표 — 월~금 5줄, 한 줄에 6교시를 쉼표로</span><textarea name="ttab" id="ttab" placeholder="국어,수학,과학,체육,사회,창체&#10;..."></textarea></div>
<div class="f"><span class="l">오늘의 알림장 (줄바꿈 그대로 표시)</span><textarea name="memo" id="memo" placeholder="내일 준비물: 색연필, 가위&#10;오늘 숙제: 수학익힘 30쪽"></textarea></div></div>
<div class="card"><h2>📻 인터넷 라디오 (4인치 스피커)</h2>
<p class="hint">메뉴의 [소리] → [인터넷 라디오]에 나옵니다. 한 줄에 <b>이름|주소</b> 형식으로 최대 5개까지 적어 주세요. 아래에서 방송을 골라 추가하거나, 직접 주소(MP3·AAC·m3u8)를 적을 수 있습니다. 비우면 기본 5개(KBS·MBC·SBS 등)가 나옵니다. KBS·MBC·SBS는 주소가 자주 바뀌어 기기가 재생할 때마다 새 주소를 받아 옵니다.</p>
<div class="f"><span class="l">방송 골라서 추가</span><div style="display:flex;gap:8px"><select id="radpre"></select><button type="button" class="btn sm" id="radadd" style="white-space:nowrap">목록에 추가</button></div></div>
<div class="f"><span class="l">방송 목록</span><textarea name="radio" id="radio" placeholder="내 방송|https://주소/stream.mp3&#10;다른 방송|https://..."></textarea></div></div>
<div class="card"><h2>🧩 내 앱 (AI로 만든 앱)</h2>
<p class="hint">AI에게 "교실에서 쓸 앱"을 부탁해 받은 <b>앱 글(JSON)</b>을 붙여 넣으면, 디스플레이의 [교실] → [내 앱]에서 바로 실행됩니다. 컴파일이 필요 없어요. (이 카드는 위쪽 [저장]과 따로 [이 칸에 저장]으로 저장됩니다.)</p>
<div class="f" style="margin-top:8px"><span class="l">칸 고르기</span><select id="aslot"><option value="0">1번 칸</option><option value="1">2번 칸</option><option value="2">3번 칸</option><option value="3">4번 칸</option></select></div>
<div class="f"><span class="l">앱 글</span><textarea id="ajson" style="min-height:160px;font-family:monospace;font-size:13px" placeholder='{"name":"급식 투표","vars":{"좋아요":0},"items":[{"type":"counter","text":"좋아요","var":"좋아요"}]}'></textarea></div>
<div style="display:flex;gap:8px;flex-wrap:wrap;margin-top:8px"><button type="button" id="asave">이 칸에 저장</button><button type="button" id="aex1">예제: 투표</button><button type="button" id="aex2">예제: 당번 뽑기</button><button type="button" id="aex3">예제: 활동 타이머</button></div>
<div class="hint" id="amsg" style="margin-top:8px"></div>
<p class="hint">만들 수 있는 부품: <b>label</b>(글) · <b>counter</b>(숫자 +/−) · <b>button</b>(눌러서 do 실행: add/sub/set/reset) · <b>timer</b>(sec초) · <b>pick</b>(list에서 무작위). 글자 안의 {변수이름}과 {time}은 값으로 바뀝니다.</p></div>
<div class="card"><h2>💾 설정 백업</h2>
<p class="hint">Wi-Fi·노션 키·시간표·내 앱 등 모든 설정은 기기 안에 사본으로도 저장되어, 펌웨어를 설치한 뒤에도 자동으로 되살아납니다. 그래도 안전하게 <b>파일로 보관</b>해 두세요. (노션 키가 들어 있으니 다른 사람에게 주지 마세요.)</p>
<div style="display:flex;gap:8px;flex-wrap:wrap;margin-top:8px"><button type="button" id="cfgdl">백업 파일 내려받기</button><button type="button" id="cfgup">백업 파일 불러오기</button><input type="file" id="cfgfile" accept=".json,application/json" style="display:none"></div>
<div class="hint" id="cfgmsg" style="margin-top:8px"></div></div>
<div class="card"><h2>🎨 화면 꾸미기</h2>
<div class="f" style="margin-top:8px"><span class="l">배경 색</span><div id="sws" style="display:flex;flex-wrap:wrap;gap:8px;margin-top:6px"></div></div>
<div class="f"><span class="l">배경 장식</span><select name="deco" id="deco"><option value="1">하트 · 거품 · 반짝이</option><option value="2">별빛</option><option value="0">없음</option></select></div>
<div class="f"><span class="l">시계 모양 (시계 화면을 눌러도 바뀝니다)</span><select name="clk" id="clk"><option value="0">꽉 찬 숫자</option><option value="1">마법 천문 시계</option><option value="2">하이테크</option><option value="3">바늘 시계</option><option value="4">플립 시계</option><option value="5">네온 7세그먼트</option><option value="6">한글 말하는 시계</option><option value="7">달력 카드</option></select></div>
<div class="f" id="pclkbox"><span class="l">화면 떨림 조절 (4인치) — 숫자가 클수록 덜 깜빡이지만 줄이 깨지면 낮춰 주세요. 바꾸면 기기가 다시 시작됩니다.</span><select name="pclk" id="pclk"><option value="8">8 (가장 안정, 기본)</option><option value="10">10</option><option value="12">12</option><option value="14">14</option><option value="16">16 (가장 부드러움)</option></select></div></div>
<div class="card"><h2>🔗 바로가기 (최대 6개)</h2>
<p class="hint">버튼 이름과 주소를 넣으세요. 디스플레이에서 누르면 USB로 연결된 PC에서 열리고 QR 코드도 표시됩니다.</p>
<div id="links"></div></div>
</section>
<section class="sec" id="s-screen">
<div class="card"><h2>🏠 첫 화면</h2>
<p class="hint">기기를 켰을 때, 그리고 아무도 만지지 않아 처음으로 돌아갈 때 보여 줄 화면입니다.</p>
<select name="st" id="st0"><option value="0">오늘의 급식</option><option value="1">메뉴 (타일 화면)</option><option value="2">시계</option><option value="3">날씨</option><option value="4">사진 액자</option><option value="5">데스크 버디</option><option value="6">오늘의 한마디</option></select></div>
<div class="card"><h2>🔒 화면 잠금</h2>
<p class="hint">대기 화면(버디)에서 화면을 눌러 다시 들어올 때 이 <b>4자리 숫자</b>를 입력해야 합니다. 비워 두면 잠금을 쓰지 않아요. (무선 리모컨은 잠금 없이 들어갑니다.)</p>
<input name="lk" id="lk" type="text" inputmode="numeric" maxlength="4" pattern="[0-9]{4}" placeholder="예: 1234" autocomplete="off"></div>
<div class="card"><h2>🎮 무선 리모컨</h2>
<p class="hint">ESP32-C3 리모컨 버튼으로 이 디스플레이를 조작합니다. 리모컨 스케치에 적은 <b>같은 4자리 숫자</b>를 넣으세요. 교실마다 다른 숫자를 쓰면 섞이지 않아요. 0이면 사용하지 않습니다.</p>
<input name="rk" id="rk" type="number" min="0" max="9999" inputmode="numeric">
<div class="hint" id="wstat" style="margin-bottom:6px"></div>
<div class="hint" id="rstat" style="margin-top:10px">수신 상태를 확인하는 중…</div></div>
<div class="card"><h2>🖥️ 화면</h2>
<div class="tg" style="border-top:0;margin-top:0;padding-top:4px"><div><b>화면 신호 반전</b><small>화면에 작은 점이 자글자글 반짝일 때만 켜 보세요. 저장하면 디스플레이가 다시 켜집니다.</small></div><label class="sw"><input type="checkbox" name="inv" id="inv"><i></i></label></div></div>
<div class="card"><h2>ℹ️ 기기 정보</h2><dl class="kv" style="margin-top:10px"><dt>펌웨어</dt><dd id="iv"></dd><dt>Wi-Fi</dt><dd id="iw"></dd><dt>주소</dt><dd id="ia"></dd><dt>화면 크기</dt><dd id="is"></dd></dl></div>
</section>
</form>
<div class="sv"><div class="in"><div class="st" id="st">모든 설정이 저장되어 있어요</div><button type="button" class="btn pri" id="save" disabled>저장하기</button></div></div>
<div class="toast" id="toast"></div>
<script>
const C = /*CFG*/;
const $ = id => document.getElementById(id);
const q = '?pin=' + C.pin;
let dirty = false;
function toast(t, k) { const e = $('toast'); e.textContent = t; e.className = 'toast on ' + (k || ''); clearTimeout(toast.t); toast.t = setTimeout(() => e.className = 'toast', 3200); }
function mark() { if (dirty) return; dirty = true; $('st').textContent = '저장하지 않은 변경 사항이 있어요'; $('st').className = 'st d'; $('save').disabled = false; }
// 탭
function tab(t) {
  document.querySelectorAll('.tabs button').forEach(b => b.classList.toggle('on', b.dataset.t === t));
  document.querySelectorAll('.sec').forEach(s => s.classList.toggle('on', s.id === 's-' + t));
  history.replaceState(null, '', '#' + t); window.scrollTo(0, 0);
}
$('tabs').onclick = e => { const b = e.target.closest('button'); if (b) tab(b.dataset.t); };
// 값 채우기
$('ver').textContent = 'v' + C.ver;
$('iv').textContent = C.ver; $('iw').textContent = C.ssid || '(연결 안 됨)'; $('ia').textContent = C.ip || '-'; $('is').textContent = C.w + ' × ' + C.h;
if (C.rst > 0) $('cfgmsg').textContent = '♻️ 설치로 지워진 설정 ' + C.rst + '개를 기기 안 백업에서 자동으로 되살렸어요.';
$('tst').value = C.tst || '09:00'; $('tcl').value = C.tcl; $('tbk').value = C.tbk; $('tlu').value = C.tlu; $('ttab').value = C.ttab || ''; $('memo').value = C.memo || ''; $('radio').value = C.radio || '';
const RADP = [['KBS 1라디오 (중계)','http://serpent0.duckdns.org:8088/kbs1radio.pls'],['KBS 해피FM (중계)','http://serpent0.duckdns.org:8088/kbs2radio.pls'],['KBS 클래식FM (중계)','http://serpent0.duckdns.org:8088/kbsfm.pls'],['KBS 쿨FM (중계)','http://serpent0.duckdns.org:8088/kbs2fm.pls'],['MBC 표준FM (중계)','http://serpent0.duckdns.org:8088/mbcsfm.pls'],['MBC FM4U (중계)','http://serpent0.duckdns.org:8088/mbcfm.pls'],['SBS 파워FM (중계)','http://serpent0.duckdns.org:8088/sbsfm.pls'],['SBS 러브FM (중계)','http://serpent0.duckdns.org:8088/sbs2fm.pls'],['KBS 1라디오 (공식)','https://cfpwwwapi.kbs.co.kr/api/v1/landing/live/channel_code/21'],['KBS 해피FM (2라디오) (공식)','https://cfpwwwapi.kbs.co.kr/api/v1/landing/live/channel_code/22'],['KBS 3라디오 (공식)','https://cfpwwwapi.kbs.co.kr/api/v1/landing/live/channel_code/23'],['KBS 클래식FM (공식)','https://cfpwwwapi.kbs.co.kr/api/v1/landing/live/channel_code/24'],['KBS 쿨FM (공식)','https://cfpwwwapi.kbs.co.kr/api/v1/landing/live/channel_code/25'],['KBS 한민족방송 (공식)','https://cfpwwwapi.kbs.co.kr/api/v1/landing/live/channel_code/26'],['MBC 표준FM (공식)','https://sminiplay.imbc.com/aacplay.ashx?agent=webapp&channel=sfm'],['MBC FM4U (공식)','https://sminiplay.imbc.com/aacplay.ashx?agent=webapp&channel=mfm'],['SBS 파워FM (공식)','https://apis.sbs.co.kr/play-api/1.0/livestream/powerpc/powerfm?protocol=hls&ssl=Y'],['SBS 러브FM (공식)','https://apis.sbs.co.kr/play-api/1.0/livestream/lovepc/lovefm?protocol=hls&ssl=Y'],['EBS FM','https://ebsonair.ebs.co.kr/fmradiofamilypc/familypc1m/playlist.m3u8'],['EBS 반디 외국어','http://new_iradio.ebs.co.kr/iradio/iradiolive_m4a/playlist.m3u8'],['CBS 표준FM','http://aac.cbs.co.kr/cbs981/cbs981.stream/playlist.m3u8'],['CBS 음악FM','http://aac.cbs.co.kr/cbs939/cbs939.stream/playlist.m3u8'],['CBS JOY4U','http://aac.cbs.co.kr/cbscmc/cbscmc_96k.stream/playlist.m3u8'],['YTN 뉴스FM','https://radiolive.ytn.co.kr/radio/_definst_/20211118_fmlive/playlist.m3u8'],['OBS 라디오','https://vod3.obs.co.kr:444/live/obsstream1/radio.stream/playlist.m3u8'],['TBS FM','http://tbs.hscdn.com/tbsradio/fm/playlist.m3u8'],['TBS eFM','http://tbs.hscdn.com/tbsradio/efm/playlist.m3u8'],['국악방송','https://mgugaklive.nowcdn.co.kr/gugakradio/gugakradio.stream/playlist.m3u8'],['iFM 경인방송','http://180.131.1.27:1935/live/aod1/playlist.m3u8'],['관악FM','http://onair.radiogfm.net:8003'],['TBN 대전교통방송','http://radio2.tbn.or.kr:1935/daejeon/myStream/playlist.m3u8'],['안동MBC FM4U','https://live.andongmbc.co.kr/live/fmlive/playlist.m3u8'],['아리랑 제주FM','http://amdlive.ctnd.com.edgesuite.net/arirang_3ch/arirang_3ch_audio/playlist.m3u8'],['국방FM','https://mediaworks.dema.mil.kr/live_edge/audio.sdp/playlist.m3u8'],['SomaFM Groove Salad','https://ice1.somafm.com/groovesalad-128-mp3'],['SomaFM Drone Zone','https://ice1.somafm.com/dronezone-128-mp3'],['SomaFM Secret Agent','https://ice1.somafm.com/secretagent-128-mp3'],['Radio Paradise','https://stream.radioparadise.com/mp3-128'],['KEXP (미국 시애틀)','https://kexp.streamguys1.com/kexp160.aac']];
$('radpre').innerHTML = RADP.map((r, i) => '<option value="' + i + '">' + r[0] + '</option>').join('');
$('radadd').onclick = () => { const r = RADP[+$('radpre').value]; const ta = $('radio'); const n = ta.value.split('\n').filter(x => x.trim()).length; if (n >= 12) { alert('방송은 최대 12개까지입니다. 줄을 지운 뒤 추가하세요.'); return; } ta.value = (ta.value.trim() ? ta.value.trim() + '\n' : '') + r[0] + '|' + r[1]; };
$('cal').value = C.cal; $('ndb').value = C.nd || ''; if (C.nt) $('ntok').placeholder = '●●●● 저장됨 (비워 두면 유지, - 입력 시 삭제)'; $('news').value = C.news; $('inv').checked = !!C.inv; $('count').value = C.count; $('names').value = C.names;
for (const id of ['ns', 'ne']) for (let h = 0; h < 24; h++) { const o = document.createElement('option'); o.value = h; o.textContent = h + '시'; $(id).append(o); }
$('fi').value = C.fi; $('fr').checked = !!C.fr; $('fa').value = C.fa; $('bd').value = C.bd; $('st0').value = C.st; $('rk').value = C.rk; $('lk').value = C.lk || ''; $('na').checked = !!C.na;
$('ns').value = C.ns; $('ne').value = C.ne; $('md').value = C.md; $('ml').value = C.ml;
const MOODS = {4: 'radial-gradient(circle at 20% 40%,#fff 0 1px,transparent 2px),radial-gradient(circle at 60% 25%,#cfe 0 1px,transparent 2px),radial-gradient(circle at 80% 65%,#fff 0 1.5px,transparent 3px),radial-gradient(circle at 40% 75%,#fed 0 1px,transparent 2px),linear-gradient(90deg,#050a1e,#0c1636,#18244a)', 0: 'linear-gradient(90deg,#ff7a1e,#ff9637,#ffbe64)', 1: 'linear-gradient(90deg,#4628a0,#ff5e62,#ffaa5a)', 2: 'linear-gradient(90deg,#3bd5a0,#4aa8ff,#a56bff)', 3: 'linear-gradient(90deg,#6e8ceb,#aac3ff,#ebf0ff)', 5: 'radial-gradient(ellipse at 50% 50%,#b89ad0 0,#5a4c8c 22%,#222a66 45%,#03050f 80%)', 6: 'linear-gradient(90deg,#5a1e78,#e0508c,#ff9a6a,#8a4cd8)', 7: 'linear-gradient(90deg,#18103a,#5c2c60,#ffbdd2)', 8: 'linear-gradient(90deg,#040c14,#0e2e22,#aaff6e)', 9: 'linear-gradient(90deg,#06284f,#0c4c82,#04122a)', 10: 'linear-gradient(90deg,#0a0406,#8c2a0a,#ffb03c)'};
function sw() { $('msw').style.background = MOODS[+$('md').value]; }
$('md').addEventListener('change', sw); sw();
// 날씨 지역
const CITIES = '서울,37.5665,126.978;부산,35.1796,129.0756;대구,35.8714,128.6014;인천,37.4563,126.7052;광주,35.1595,126.8526;대전,36.3504,127.3845;울산,35.5384,129.3114;세종,36.48,127.289;수원,37.2636,127.0286;성남,37.42,127.1265;고양,37.6584,126.832;용인,37.2411,127.1776;창원,35.2279,128.6811;청주,36.6424,127.489;천안,36.8151,127.1139;전주,35.8242,127.148;포항,36.019,129.3435;경주,35.8562,129.2247;구미,36.1195,128.3446;안동,36.5684,128.7294;김천,36.1398,128.1136;영주,36.8057,128.6241;영천,35.9733,128.9386;상주,36.4108,128.159;경산,35.8251,128.7414;문경,36.5867,128.1867;칠곡,35.993,128.401;청도,35.6475,128.734;울진,36.9931,129.4005;영덕,36.415,129.3653;울릉,37.4844,130.9057;춘천,37.8813,127.7298;강릉,37.7519,128.8761;원주,37.3422,127.9202;목포,34.8118,126.3922;여수,34.7604,127.6622;순천,34.9507,127.4872;군산,35.9676,126.7369;제주,33.4996,126.5312';
function setPlace(n, la, lo) { $('wname').value = n; $('wlat').value = la; $('wlon').value = lo; $('wcur').textContent = '📍 ' + n; mark(); }
$('wname').value = C.wname; $('wlat').value = C.wlat; $('wlon').value = C.wlon; $('wcur').textContent = '📍 ' + C.wname;
const wsel = $('wsel');
CITIES.split(';').forEach(t => { const p = t.split(','); const o = document.createElement('option'); o.value = t; o.textContent = p[0]; wsel.append(o); });
wsel.onchange = () => { if (wsel.value) { const p = wsel.value.split(','); setPlace(p[0], p[1], p[2]); wsel.value = ''; } };
$('wgo').onclick = async () => {
  const s = $('wq').value.trim(), res = $('wres'); if (!s) return;
  res.textContent = '검색 중…';
  try {
    const j = await (await fetch('https://geocoding-api.open-meteo.com/v1/search?count=6&language=ko&name=' + encodeURIComponent(s))).json();
    res.textContent = ''; if (!j.results || !j.results.length) { res.textContent = '찾지 못했어요. 영어로 다시 검색해 보세요.'; return; }
    j.results.forEach(r => {
      const b = document.createElement('button'); b.type = 'button'; b.className = 'btn sm';
      b.textContent = [r.name, r.admin1, r.country].filter(Boolean).join(', ');
      b.onclick = () => { setPlace(r.name, r.latitude.toFixed(4), r.longitude.toFixed(4)); res.textContent = ''; };
      res.append(b);
    });
  } catch (e) { res.textContent = '검색하지 못했어요. 인터넷 연결을 확인해 주세요.'; }
};
// 바로가기
const box = $('links');
for (let i = 0; i < 6; i++) {
  const l = C.links[i] || {n: '', u: ''};
  const row = document.createElement('div'); row.className = 'g12';
  const a = document.createElement('input'); a.name = 'ln' + i; a.placeholder = '이름'; a.value = l.n; a.maxLength = 20;
  const b = document.createElement('input'); b.name = 'lu' + i; b.placeholder = 'https://'; b.value = l.u; b.maxLength = 200;
  row.append(a, b); box.append(row);
}
// 저장 (페이지를 새로 읽지 않고 저장)
$('f').addEventListener('input', mark); $('f').addEventListener('change', mark);
$('save').onclick = async () => {
  const btn = $('save'); btn.disabled = true; btn.textContent = '저장 중…';
  try {
    const fd = new FormData($('f')); fd.delete('fit'); fd.append('pin', C.pin);
    const r = await fetch('/save', {method: 'POST', headers: {'Content-Type': 'application/x-www-form-urlencoded;charset=UTF-8'}, body: new URLSearchParams(fd)});
    const t = await r.text();
    if (!r.ok) throw new Error('x');
    dirty = false; $('st').textContent = '모든 설정이 저장되어 있어요'; $('st').className = 'st';
    toast(t.trim() === 'RESTART' ? '저장했어요. 화면 신호를 적용하려고 기기가 다시 시작돼요' : '저장했어요. 디스플레이에 바로 적용됩니다', 'ok');
  } catch (e) { btn.disabled = false; toast('저장하지 못했어요. 기기와 같은 Wi-Fi인지 확인해 주세요', 'bad'); }
  btn.textContent = '저장하기';
};
window.addEventListener('beforeunload', e => { if (dirty) { e.preventDefault(); e.returnValue = ''; } });
// 사진
async function list() {
  try {
    const r = await (await fetch('/plist' + q)).json();
    $('cnt').textContent = r.files.length + '장 · 남은 공간 ' + (r.free / 1048576).toFixed(1) + 'MB';
    const g = $('grid'); g.innerHTML = '';
    if (!r.files.length) { g.innerHTML = '<div class="empty">아직 사진이 없어요</div>'; return; }
    r.files.forEach(f => {
      const d = document.createElement('div'); d.className = 'ph';
      const i = document.createElement('img'); i.loading = 'lazy'; i.src = '/pimg' + q + '&n=' + encodeURIComponent(f);
      const b = document.createElement('button'); b.type = 'button'; b.textContent = '✕';
      b.onclick = async () => { await fetch('/pdel' + q + '&n=' + encodeURIComponent(f), {method: 'POST'}); list(); };
      d.append(i, b); g.append(d);
    });
  } catch (e) {}
}
const TARGET = C.w * C.h <= 250000 ? 130000 : 200000;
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
    if (!b) continue; best = b; if (b.size <= TARGET) break;
  }
  return best && best.size < 420000 ? best : null;
}
const queue = []; let running = false, okN = 0, totN = 0, doneN = 0, seq = 0, inSum = 0, outSum = 0;
async function run() {
  if (running) return; running = true; $('bar').style.display = 'block';
  while (queue.length) {
    const f = queue.shift(), mode = document.querySelector('input[name=fit]:checked').value;
    $('msg').textContent = (doneN + 1) + ' / ' + totN + ' 줄여서 올리는 중… (창을 닫지 마세요)';
    try {
      const b = await prep(f, mode);
      if (b) {
        const fd = new FormData(); fd.append('f', b, 'p' + Date.now() + '_' + String(seq++).padStart(3, '0') + '.jpg');
        const r = await fetch('/pup' + q, {method: 'POST', body: fd});
        if (r.ok) { okN++; inSum += f.size; outSum += b.size; }
        else { toast('저장 공간이 부족하거나 100장을 넘었어요', 'bad'); queue.length = 0; }
      }
    } catch (e) {}
    doneN++; $('bi').style.width = Math.round(doneN / totN * 100) + '%';
  }
  running = false;
  $('msg').textContent = okN ? okN + '장을 올렸어요 (원본 ' + (inSum / 1048576).toFixed(1) + 'MB → ' + (outSum / 1048576).toFixed(1) + 'MB로 줄임)' : '올리지 못했어요';
  okN = totN = doneN = inSum = outSum = 0; setTimeout(() => { $('bar').style.display = 'none'; $('bi').style.width = '0'; }, 800); list();
}
function add(files) { const fs = [...files].filter(f => f.type.startsWith('image/')); if (!fs.length) return; totN += fs.length; queue.push(...fs); run(); }
$('pick').onclick = () => $('files').click();
$('files').onchange = () => { add($('files').files); $('files').value = ''; };
document.addEventListener('paste', e => add(e.clipboardData ? e.clipboardData.files : []));
const dz = $('drop');
['dragover', 'dragenter'].forEach(n => dz.addEventListener(n, e => { e.preventDefault(); dz.classList.add('on'); }));
['dragleave', 'drop'].forEach(n => dz.addEventListener(n, e => { e.preventDefault(); dz.classList.remove('on'); }));
dz.addEventListener('drop', e => add(e.dataTransfer.files));

// 내 앱
const EX = [
  {"name":"급식 투표","vars":{"좋아요":0,"별로":0},"items":[{"type":"label","text":"오늘 급식 어땠어요?"},{"type":"counter","text":"맛있어요","var":"좋아요"},{"type":"counter","text":"별로예요","var":"별로"},{"type":"button","text":"처음부터","do":["reset"]}]},
  {"name":"청소 당번 뽑기","vars":{"당번":"-"},"items":[{"type":"label","text":"오늘의 청소 구역"},{"type":"pick","text":"교실","var":"당번","list":["칠판","바닥","창문","쓰레기통","사물함"]},{"type":"label","text":"지금 시각 {time}"}]},
  {"name":"활동 타이머","vars":{"라운드":1},"items":[{"type":"timer","text":"토의 시간","sec":180},{"type":"timer","text":"발표 시간","sec":60},{"type":"counter","text":"라운드","var":"라운드"},{"type":"button","text":"다음 라운드","do":["add 라운드 1"]}]}
];
async function aload() { try { $('ajson').value = await (await fetch('/appget' + q + '&slot=' + $('aslot').value)).text(); } catch (e) {} }
$('aslot').onchange = aload; aload();
for (let i = 1; i <= 3; i++) $('aex' + i).onclick = () => { $('ajson').value = JSON.stringify(EX[i - 1], null, 1); };
$('asave').onclick = async () => {
  $('amsg').textContent = '저장하는 중…';
  try {
    const r = await (await fetch('/appsave' + q, {method: 'POST', headers: {'Content-Type': 'application/x-www-form-urlencoded;charset=UTF-8'}, body: new URLSearchParams({slot: $('aslot').value, json: $('ajson').value})})).json();
    $('amsg').textContent = (r.ok ? '✅ ' : '⚠️ ') + r.msg;
  } catch (e) { $('amsg').textContent = '⚠️ 기기에 연결되지 않았어요'; }
};

// 설정 백업
$('cfgdl').onclick = () => { location.href = '/cfgexport' + q; };
$('cfgup').onclick = () => $('cfgfile').click();
$('cfgfile').onchange = async () => {
  const f = $('cfgfile').files[0]; if (!f) return;
  if (!confirm('백업 파일로 설정을 덮어쓰고 기기를 다시 시작할까요?')) return;
  $('cfgmsg').textContent = '불러오는 중…';
  try {
    const r = await (await fetch('/cfgimport' + q, {method: 'POST', headers: {'Content-Type': 'application/x-www-form-urlencoded;charset=UTF-8'}, body: new URLSearchParams({json: await f.text()})})).json();
    $('cfgmsg').textContent = (r.ok ? '✅ ' : '⚠️ ') + r.msg;
  } catch (e) { $('cfgmsg').textContent = '⚠️ 기기에 연결되지 않았어요(다시 시작 중일 수 있어요)'; }
};

// 화면 꾸미기
(function () {
  const SW = [[-1, '요일마다 자동', '#ff86b5', '#6dbbff'], [1, '딸기우유', '#ff86b5', '#c24a8c'], [2, '복숭아', '#ffa573', '#d0594a'], [3, '민트', '#4ad6ba', '#2a8c9b'], [4, '하늘', '#6dbbff', '#5069d2'], [5, '포도', '#bc84ff', '#8445be'], [6, '레모네이드', '#ffb04a', '#d06475'], [0, '라벤더', '#9a86f5', '#5a47b0'], [8, '숲속', '#3fa56b', '#14503c'], [9, '초코우유', '#d1966f', '#7a4334'], [11, '바다', '#25a0d8', '#0f4f96'], [10, '회색', '#7b8396', '#2f3342'], [7, '밤하늘', '#1b2a6b', '#070b24']];
  const box = $('sws');
  SW.forEach(([v, n, a, b]) => {
    const l = document.createElement('label');
    l.style.cssText = 'cursor:pointer;display:flex;flex-direction:column;align-items:center;gap:4px;font-size:12px;width:64px';
    l.innerHTML = '<input type="radio" name="thm" value="' + v + '" style="display:none"><span style="width:52px;height:52px;border-radius:50%;background:linear-gradient(160deg,' + a + ',' + b + ');border:3px solid transparent;display:block"></span>' + n;
    box.appendChild(l);
  });
  function mark() { box.querySelectorAll('label').forEach(l => { const r = l.querySelector('input'); l.querySelector('span').style.borderColor = r.checked ? '#fff' : 'transparent'; l.querySelector('span').style.boxShadow = r.checked ? '0 0 0 2px #ff86b5' : 'none'; }); }
  box.onchange = mark;
  const t = (C.thm === undefined ? -1 : C.thm);
  (box.querySelector('input[value="' + t + '"]') || box.querySelector('input')).checked = true; mark();
  $('deco').value = C.deco === undefined ? 1 : C.deco;
  $('clk').value = C.clk || 0;
  $('pclk').value = C.pclk || 8;
  if (!C.sq) $('pclkbox').style.display = 'none';
})();
$('delall').onclick = async () => { if (confirm('저장된 사진을 모두 지울까요?')) { await fetch('/pdelall' + q, {method: 'POST'}); list(); } };
list();
if (location.hash.length > 1 && document.getElementById('s-' + location.hash.slice(1))) tab(location.hash.slice(1));

async function rinfo() {
  if (!document.getElementById('s-screen').classList.contains('on')) return;
  try {
    const r = await (await fetch('/rinfo' + q)).json(), e = $('rstat');
    $('wstat').innerHTML = '신호 세기 ' + r.rssi + ' dBm · 끊김 ' + r.wd + '회' + (r.wd ? ' (마지막 사유 ' + r.wr + ')' : '');
    if (!r.all) e.innerHTML = '아직 리모컨 신호를 받지 못했어요. (디스플레이 Wi-Fi 채널 ' + r.ch + ') 리모컨 버튼을 눌러 보세요.';
    else if (!r.ok) e.innerHTML = '신호는 오지만 <b style="color:var(--bad)">코드가 달라요</b>. 리모컨 코드 ' + r.code + ' ↔ 여기 ' + r.my + '. 같은 숫자로 맞춰 주세요.';
    else e.innerHTML = '<b style="color:var(--ok)">리모컨 연결됨</b> · ' + r.ok + '번 받음 · 마지막 신호 ' + r.age + '초 전';
  } catch (x) {}
}
setInterval(rinfo, 1500); rinfo();
</script>
)HTML";

static const char PAGE_SAVED[] = R"HTML(<div class="alert" style="background:#12301f;border-color:#2b8a5a">저장했어요. 디스플레이에 바로 적용됩니다.</div>
<p style="text-align:center;margin-top:16px"><a href="javascript:history.back()">← 돌아가기</a></p>
)HTML";

static const char PAGE_BAD[] = R"HTML(<div class="alert">비밀번호가 맞지 않아요.<br><span class="hint">디스플레이 [설정] 화면의 4자리 숫자를 다시 확인해 주세요.</span></div>
<p style="text-align:center;margin-top:16px"><a href="/">← 다시 입력</a></p>
)HTML";

static const char PAGE_TAIL[] = "</div></body></html>";
