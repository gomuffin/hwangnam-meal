# 황남초 화면 보내기 — PC 화면을 ESP32 터치 디스플레이로 보냅니다.
import io, os, shutil, socket, struct, subprocess, threading, time, webbrowser, tkinter as tk
from tkinter import ttk, messagebox
import mss
try:
    import serial
    import serial.tools.list_ports as lp
except Exception:
    serial = None
from PIL import Image

PORT, DPORT = 8765, 8766
try:
    import ctypes
    ctypes.windll.shcore.SetProcessDpiAwareness(2)  # 화면 좌표가 실제 픽셀과 맞도록
except Exception:
    pass


def open_site(url, w, h):
    """사이트를 앱 창(주소창 없는 창)으로 열고, 그 창이 놓일 영역을 돌려줌"""
    if not url.startswith("http"):
        url = "https://" + url
    sc = 2 if w == h else 1.6
    ww, wh = int(min(w * sc, 1280)), int(min(h * sc, 1280))
    if w != h:
        wh = int(ww * h / w)
    cands = [shutil.which("msedge"), shutil.which("chrome"),
             r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe",
             r"C:\Program Files\Microsoft\Edge\Application\msedge.exe",
             r"C:\Program Files\Google\Chrome\Application\chrome.exe"]
    for c in cands:
        if c and os.path.exists(c):
            subprocess.Popen([c, f"--app={url}", "--window-position=0,0", f"--window-size={ww},{wh}",
                              "--user-data-dir=" + os.path.join(os.environ.get("TEMP", "."), "hwangnam_screen_profile")])
            return {"left": 0, "top": 0, "width": ww, "height": wh}
    webbrowser.open(url)
    return None


def discover(timeout=1.5):
    found = {}
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.setsockopt(socket.SOL_SOCKET, socket.SO_BROADCAST, 1)
    s.settimeout(0.3)
    end = time.time() + timeout
    while time.time() < end:
        try:
            s.sendto(b"HMSC?", ("255.255.255.255", DPORT))
            while True:
                d, a = s.recvfrom(64)
                if d.startswith(b"HMSC!"):
                    w, h = d[5:].decode().split(",")
                    found[a[0]] = (int(w), int(h))
        except socket.timeout:
            pass
        except OSError:
            break
    s.close()
    return found


_last = [0.0, ""]


def open_url_safe(url, say=None):
    url = url.strip()
    if not (url.startswith("http://") or url.startswith("https://")):
        return
    if url == _last[1] and time.time() - _last[0] < 3:  # USB와 Wi-Fi로 같은 신호가 두 번 와도 한 번만
        return
    _last[0], _last[1] = time.time(), url
    webbrowser.open(url)
    if say:
        say("열었어요: " + url[:40])


def udp_listener(say):
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    try:
        s.bind(("", 8767))
    except OSError:
        return
    while True:
        try:
            d, a = s.recvfrom(1024)
            t = d.decode("utf-8", "ignore")
            if t.startswith("HMOPEN "):
                open_url_safe(t[7:], say)
        except Exception:
            time.sleep(0.5)


def serial_listener(say):
    """USB로 꽂힌 디스플레이가 보내는 '@OPEN 주소'를 받아 엶"""
    if serial is None:
        return
    port, ser = None, None
    while True:
        try:
            if ser is None:
                for p in lp.comports():
                    if p.vid in (0x1A86, 0x10C4, 0x0403, 0x303A):  # CH34x, CP210x, FTDI, Espressif
                        try:
                            ser = serial.Serial(p.device, 115200, timeout=0.5)
                            break
                        except Exception:
                            ser = None
                if ser is None:
                    time.sleep(3)
                    continue
            line = ser.readline().decode("utf-8", "ignore").strip()
            if line.startswith("@OPEN "):
                open_url_safe(line[6:], say)
        except Exception:
            try:
                ser.close()
            except Exception:
                pass
            ser = None
            time.sleep(2)


class App:
    def __init__(self, root):
        self.root = root
        root.title("황남초 화면 보내기")
        root.geometry("440x420")
        f = ttk.Frame(root, padding=14)
        f.pack(fill="both", expand=True)
        self.dev = {}
        ttk.Label(f, text="디스플레이").grid(row=0, column=0, sticky="w")
        self.ip = ttk.Combobox(f, width=22)
        self.ip.grid(row=0, column=1, sticky="we", padx=6)
        ttk.Button(f, text="찾기", command=self.find).grid(row=0, column=2)
        ttk.Label(f, text="보낼 화면").grid(row=1, column=0, sticky="w", pady=8)
        self.mon = ttk.Combobox(f, state="readonly", width=22)
        self.mon.grid(row=1, column=1, columnspan=2, sticky="we", padx=6)
        with mss.mss() as m:
            self.mons = m.monitors[1:]
        names = [f"모니터 {i+1} ({x['width']}x{x['height']})" for i, x in enumerate(self.mons)]
        names.append("화면 일부 영역(직접 입력)")
        self.mon["values"] = names
        self.mon.current(0)
        self.reg = ttk.Entry(f)
        self.reg.insert(0, "0,0,1280,720")
        self.reg.grid(row=2, column=1, columnspan=2, sticky="we", padx=6)
        ttk.Label(f, text="영역 x,y,너비,높이").grid(row=2, column=0, sticky="w")
        ttk.Label(f, text="맞춤 방식").grid(row=3, column=0, sticky="w", pady=8)
        self.fit = ttk.Combobox(f, state="readonly", values=["전체 보이기(여백)", "꽉 채우기(가장자리 잘림)", "늘려 채우기"])
        self.fit.current(0)
        self.fit.grid(row=3, column=1, columnspan=2, sticky="we", padx=6)
        ttk.Label(f, text="속도(초당)").grid(row=4, column=0, sticky="w")
        self.fps = tk.Scale(f, from_=2, to=15, orient="horizontal")
        self.fps.set(8)
        self.fps.grid(row=4, column=1, columnspan=2, sticky="we", padx=6)
        ttk.Label(f, text="화질").grid(row=5, column=0, sticky="w")
        self.q = tk.Scale(f, from_=30, to=90, orient="horizontal")
        self.q.set(65)
        self.q.grid(row=5, column=1, columnspan=2, sticky="we", padx=6)
        ttk.Label(f, text="웹사이트").grid(row=6, column=0, sticky="w")
        self.url = ttk.Entry(f)
        self.url.grid(row=6, column=1, columnspan=2, sticky="we", padx=6)
        ttk.Label(f, text="주소를 적으면 그 사이트를 열어서 보내요 (비우면 위에서 고른 화면)", foreground="#666").grid(row=7, column=0, columnspan=3, sticky="w")
        self.btn = ttk.Button(f, text="보내기 시작", command=self.toggle)
        self.btn.grid(row=8, column=0, columnspan=3, pady=12, sticky="we")
        self.st = ttk.Label(f, text="이 창을 켜 두면 디스플레이의 [바로가기]로 사이트가 열려요.")
        self.st.grid(row=9, column=0, columnspan=3, sticky="w")
        f.columnconfigure(1, weight=1)
        self.run = False
        root.protocol("WM_DELETE_WINDOW", self.close)
        root.after(300, self.find)
        threading.Thread(target=udp_listener, args=(self.say,), daemon=True).start()
        threading.Thread(target=serial_listener, args=(self.say,), daemon=True).start()

    def find(self):
        self.st["text"] = "찾는 중…"
        self.root.update()
        self.dev = discover()
        self.ip["values"] = list(self.dev)
        if self.dev:
            self.ip.set(next(iter(self.dev)))
            self.st["text"] = f"{len(self.dev)}대 찾음"
        else:
            self.st["text"] = "못 찾았어요. 주소를 직접 입력해도 돼요."

    def toggle(self):
        if self.run:
            self.run = False
            return
        ip = self.ip.get().strip()
        if not ip:
            messagebox.showinfo("안내", "디스플레이 주소를 입력하거나 [찾기]를 누르세요.")
            return
        size = self.dev.get(ip, (480, 480))
        self.site_area = None
        if self.url.get().strip():
            self.site_area = open_site(self.url.get().strip(), *size)
            if self.site_area:
                time.sleep(2.5)  # 창이 뜰 때까지 잠깐 기다림
        self.run = True
        self.btn["text"] = "멈추기"
        threading.Thread(target=self.worker, args=(ip, size), daemon=True).start()

    def say(self, t):
        self.root.after(0, lambda: self.st.config(text=t))

    def worker(self, ip, size):
        W, H = size
        idx = self.mon.current()
        fit = self.fit.current()
        try:
            reg = [int(v) for v in self.reg.get().split(",")]
            area = {"left": reg[0], "top": reg[1], "width": reg[2], "height": reg[3]}
        except Exception:
            area = None
        try:
            sock = socket.create_connection((ip, PORT), timeout=5)
            sock.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
        except Exception as e:
            self.say("연결 실패: 디스플레이에서 PC화면을 열었는지 확인하세요")
            self.root.after(0, self.stopped)
            return
        n, t0 = 0, time.time()
        try:
            with mss.mss() as m:
                while self.run:
                    ts = time.time()
                    box = self.site_area or (self.mons[idx] if idx < len(self.mons) else (area or self.mons[0]))
                    shot = m.grab(box)
                    im = Image.frombytes("RGB", shot.size, shot.bgra, "raw", "BGRX")
                    if fit == 2:
                        im = im.resize((W, H), Image.BILINEAR)
                    else:
                        sc = (max if fit == 1 else min)(W / im.width, H / im.height)
                        nw, nh = max(1, round(im.width * sc)), max(1, round(im.height * sc))
                        im = im.resize((nw, nh), Image.BILINEAR)
                        cv = Image.new("RGB", (W, H), (0, 0, 0))
                        cv.paste(im, ((W - nw) // 2, (H - nh) // 2))
                        im = cv
                    b = io.BytesIO()
                    im.save(b, "JPEG", quality=self.q.get(), optimize=False, progressive=False)
                    d = b.getvalue()
                    sock.sendall(b"HS" + struct.pack("<I", len(d)) + d)
                    n += 1
                    if n % 10 == 0:
                        self.say(f"전송 중 · {n/(time.time()-t0):.1f}장/초 · {len(d)//1024}KB")
                    wait = 1.0 / self.fps.get() - (time.time() - ts)
                    if wait > 0:
                        time.sleep(wait)
        except Exception:
            self.say("연결이 끊어졌어요")
        try:
            sock.close()
        except Exception:
            pass
        self.root.after(0, self.stopped)

    def stopped(self):
        self.run = False
        self.btn["text"] = "보내기 시작"

    def close(self):
        self.run = False
        self.root.destroy()


if __name__ == "__main__":
    r = tk.Tk()
    App(r)
    r.mainloop()
