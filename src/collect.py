import sys, csv, time, threading, os, serial, msvcrt
from common import Features, read

port, session = sys.argv[1], sys.argv[2]
path = f"data/{session}.csv"
if os.path.exists(path): sys.exit("Sesi sudah ada, pakai nama lain.")
ser = serial.Serial(port, 115200, timeout=2)
input("Kosongkan ruangan (sensor PIR sudah pemanasan), lalu Enter...")
ser.write(b"R\n"); time.sleep(1); ser.reset_input_buffer()
label = None
names = {"a":"ACTIVE", "q":"QUIET_OCCUPIED", "v":"VACANT", "x":None}


def keys():
    global label
    buffer = ""

    while True:
        ch = msvcrt.getwch()

        if ch in ("\r", "\n"):
            k = buffer.strip().lower()
            buffer = ""

            if k in names:
                label = names[k]
                print("Label:", label or "JEDA")

        elif ch == "\b":
            buffer = buffer[:-1]

        elif ch == "\x03":
            break

        else:
            buffer += ch
    

threading.Thread(target=keys, daemon=True).start()
print("a=ACTIVE q=QUIET v=VACANT x=jeda (+Enter). Ctrl+C untuk selesai.")
ft, w, last, n = Features(), None, 0, 0
with open(path, "w", newline="") as f:
    try:
        while True:
            d = read(ser)
            if not d: continue
            x = ft.update(d)
            if label and time.time() - last >= 5:
                row = dict(timestamp=time.strftime("%F %T"), session_id=session, **x,
                           ldr=d["ldr"], temp=d["temp"], hum=d["hum"], label=label)
                if w is None: w = csv.DictWriter(f, row.keys()); w.writeheader()
                w.writerow(row); f.flush(); last = time.time(); n += 1
                print(n, label, "orang~", x["occupancy"], "pir60", x["pir_60s"])
    except KeyboardInterrupt:
        print("Tersimpan", n, "baris di", path)
