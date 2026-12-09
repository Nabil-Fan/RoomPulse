import json, time
from collections import deque

FEATURES = ["pir_10s","pir_60s","pir_300s","since_motion","in_60s","out_60s",
            "since_door","occupancy","last_dir"]  # LDR hanya untuk kendali

class Features:
    """Dipakai saat training DAN live, supaya hitungannya sama."""
    def __init__(self):
        self.h = deque(); self.prev = None; self.motion = self.door = None
        self.occ = self.dir = 0

    def update(self, d, now=None):
        now = now or time.time()
        p = self.prev or d
        dp, di, do = (max(0, d[k]-p[k]) for k in ("pir_total","in_total","out_total"))
        self.prev = d
        if d["pir"] or dp: self.motion = now
        if di or do:
            self.door = now; self.dir = 1 if di > do else -1
        self.occ = max(0, self.occ + di - do)
        self.h.append((now, dp, di, do))
        while now - self.h[0][0] > 300: self.h.popleft()
        total = lambda i, w: sum(r[i] for r in self.h if now - r[0] <= w)
        since = lambda t: 600 if t is None else min(600, now - t)
        return dict(pir_10s=total(1,10), pir_60s=total(1,60), pir_300s=total(1,300),
                    since_motion=round(since(self.motion),1), in_60s=total(2,60),
                    out_60s=total(3,60), since_door=round(since(self.door),1),
                    occupancy=self.occ, last_dir=self.dir)

def read(ser):
    try:
        d = json.loads(ser.readline().decode())
        return d if "pir_total" in d else None
    except (ValueError, UnicodeDecodeError):
        return None
