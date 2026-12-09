import sys, time, threading, random, csv, os
from collections import deque
import joblib, pandas as pd, serial, streamlit as st
from common import Features, FEATURES, read

PORT = sys.argv[1] if len(sys.argv) > 1 else "SIM"

class Worker:
    def __init__(self):
        self.model = joblib.load("model.joblib")
        self.hist = deque(maxlen=900); self.error = ""
        self.cfg = dict(thr=0.85, n=10, dark=0, hot=0.0)
        threading.Thread(target=self.run, daemon=True).start()

    def fake(self):
        time.sleep(1); p = int(random.random() < 0.2)
        self.total = getattr(self, "total", 0) + p
        return dict(pir=p, ir_a=0, ir_b=0, ldr=2500, temp=29.0, hum=65.0,
                    pir_total=self.total, in_total=0, out_total=0, lamp=0, fan=0)

    def run(self):
        ser = ft = None
        while True:
            try:
                if PORT != "SIM" and ser is None:
                    ser = serial.Serial(PORT, 115200, timeout=2)
                    ft = None
                if ft is None:
                    ft, vac, on, self.start = Features(), 0, True, time.time()
                d = self.fake() if PORT == "SIM" else read(ser)
                if not d: continue
                x = ft.update(d)
                prob = dict(zip(self.model.classes_, self.model.predict_proba(pd.DataFrame([x])[FEATURES])[0]))
                label = max(prob, key=prob.get); c = self.cfg
                vac = vac + 1 if label == "VACANT" and prob[label] >= c["thr"] else 0
                if label != "VACANT": on = True
                elif vac >= c["n"] and time.time() - self.start > 60: on = False
                lamp = int(on and d["ldr"] >= c["dark"])
                fan = int(on and (d["temp"] < 0 or d["temp"] >= c["hot"]))
                state = "V" if not on else "A" if label == "ACTIVE" else "Q"
                if ser: ser.write(f"C,{lamp},{fan},{state}\n".encode())
                row = dict(time=time.time(), **d, **x, label=label, **{f"p_{k}": v for k, v in prob.items()})
                row.update(lamp=lamp, fan=fan)
                self.hist.append(row); self.error = ""
                new = not os.path.exists("live_log.csv")
                with open("live_log.csv", "a", newline="") as f:
                    w = csv.DictWriter(f, row.keys())
                    if new: w.writeheader()
                    w.writerow(row)
            except Exception as e:
                self.error = str(e); ser = None; time.sleep(2)

@st.cache_resource
def worker(): return Worker()

st.set_page_config(page_title="RoomPulse", layout="wide")
st.title("RoomPulse" + (" (SIMULASI, bukan data sensor)" if PORT == "SIM" else ""))
w = worker(); s = st.sidebar
w.cfg.update(thr=s.slider("Ambang VACANT", .5, 1.0, .85),
             n=s.slider("VACANT beruntun (detik)", 3, 60, 10),
             dark=s.slider("Lampu ON jika LDR >= (makin besar makin gelap)", 0, 4095, 0),
             hot=s.slider("Kipas ON jika suhu >=", 0.0, 40.0, 0.0))

@st.fragment(run_every=1)
def view():
    if not w.hist: st.warning(f"Menunggu data... {w.error}"); return
    r = w.hist[-1]
    if time.time() - r["time"] > 5: st.error(f"KONEKSI TERPUTUS, data lama. {w.error}")
    a = st.columns(4)
    a[0].metric("Prediksi", r["label"]); a[1].metric("Perkiraan orang", r["occupancy"])
    a[2].metric("Lampu", "ON" if r["lamp"] else "OFF"); a[3].metric("Kipas", "ON" if r["fan"] else "OFF")
    b = st.columns(6)
    for col, k in zip(b, ["pir","ir_a","ir_b","ldr","temp","hum"]): col.metric(k, r[k])
    st.bar_chart(pd.Series({k[2:]: v for k, v in r.items() if k.startswith("p_")}))
    df = pd.DataFrame(w.hist); df["jam"] = pd.to_datetime(df.time, unit="s", utc=True).dt.tz_convert("Asia/Jakarta")
    st.subheader("Probabilitas"); st.line_chart(df.set_index("jam").filter(like="p_"))
    st.subheader("Aktivitas dan aktuator"); st.line_chart(df.set_index("jam")[["pir_60s","lamp","fan"]])
view()
