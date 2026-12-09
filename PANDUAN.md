# Panduan RoomPulse

## 1. Siapkan
Alat: ESP32 DevKit, PIR HC-SR501, 2 modul IR obstacle, LDR (+ resistor 10k jika bukan modul), DHT11, relay 2 channel 5V, lampu DC, kipas DC, catu daya sesuai beban, dioda 1N4007, breadboard, jumper.
Software: Arduino IDE, Python 3.10+.

## 2. Wiring (cabut USB dan catu daya saat merangkai)
| Komponen | Pin komponen | Sambung ke |
|---|---|---|
| PIR | VCC / OUT / GND | VIN (5V) / GPIO27 / GND |
| IR A (sisi luar pintu) | VCC / OUT / GND | 3V3 / GPIO32 / GND |
| IR B (sisi dalam) | VCC / OUT / GND | 3V3 / GPIO33 / GND |
| DHT11 modul | VCC / DATA / GND | 3V3 / GPIO4 / GND |
| LDR modul | VCC / AO / GND | 3V3 / GPIO34 / GND |
| Relay | VCC / IN1 / IN2 / GND | VIN / GPIO26 / GPIO25 / GND |

- LDR tanpa modul: 3V3 → resistor 10k → GPIO34 → LDR → GND.
- DHT11 tanpa modul (4 kaki): tambah resistor 10k antara DATA dan 3V3.
- Beban, per channel: (+) catu daya → COM, NO → (+) beban, (−) beban → (−) catu daya.
- Dioda paralel di kipas: garis dioda ke (+). Jika kipas punya elektronik internal (kipas PC), polaritas tetap harus benar.
- Jangan sambungkan PLN. Jangan beri 5V ke pin GPIO.

Pemasangan: dua IR berjarak 5–10 cm searah jalan orang, setinggi pinggang. PIR di sudut yang melihat area duduk, tidak menghadap kipas. LDR tidak menghadap langsung lampu demo.

## 3. Upload firmware
1. Arduino IDE → Boards Manager → pasang "esp32" (Espressif).
2. Library Manager → pasang "DHT sensor library" (Adafruit) beserta "Adafruit Unified Sensor".
3. Buka `roompulse/roompulse.ino`, pilih board "ESP32 Dev Module" dan port, Upload (tahan BOOT jika gagal connect).
4. Serial Monitor 115200: harus muncul satu baris JSON tiap detik.

## 4. Uji sensor (foto semua hasilnya)
- PIR: tunggu 60 detik, putar potensio waktu ke minimum. `pir_total` naik saat bergerak.
- IR: atur potensio jarak. Lewat A→B menaikkan `in_total`, B→A menaikkan `out_total`. Ulang 20 kali tiap arah, catat yang benar.
- LDR: ditutup, angka naik. DHT11: suhu bukan -1.
- Relay: pilih "Newline" di Serial Monitor, kirim `C,1,1,A` lalu `C,0,0,V`.
  - Logika terbalik: tukar `RELAY_ON` dan `RELAY_OFF`.
  - Relay tidak mau mati: lepas jumper JD-VCC, sambung JD-VCC ke VIN dan VCC relay ke 3V3.

## 5. Install Python
Tutup Serial Monitor dulu (port hanya bisa dipakai satu program). Di folder RoomPulse:

    pip install -r requirements.txt

Port: Windows `COM3` (lihat Device Manager), Linux `/dev/ttyUSB0`.

## 6. Ambil dataset
    python collect.py COM3 S01

Ganti S02, S03, dst. Lakukan 8 sesi, tiap sesi sekitar 6–8 menit (1 baris per 5 detik, total 550+ baris). Mulai dengan ruangan kosong. Operator mengamati dari luar pintu, di luar jangkauan sensor (laptop pakai kabel USB panjang).
Tiap sesi berisi ketiga label: kosong (`v`) → masuk dan bergerak (`a`) → duduk diam (`q`) → keluar (`v`). Variasikan 1–3 orang, satu keluar sementara lainnya tinggal, siang dan malam. Tekan `x` saat transisi. Rekam `v` dan `q` yang panjang (lebih dari 5 menit di sebagian sesi) agar perbandingan dengan timer adil.

## 7. Training
    python train.py

Hasil: `dataset.csv`, `metrics.txt` (accuracy, precision, recall, F1, perbandingan baseline), `confusion_matrix.png`, `model.joblib`. Evaluasi memakai satu sesi sebagai data uji secara bergantian. Jika `QUIET_OCCUPIED` sering jadi `VACANT`, tambah sesi duduk diam dan cek akurasi sensor pintu.

## 8. Jalankan live
    streamlit run app.py -- COM3

Tanpa alat (tetap butuh model.joblib): `streamlit run app.py`.
Mulai saat ruangan kosong (hitungan orang dari nol). Relay ON di awal, dan baru boleh OFF setelah 60 detik serta VACANT yakin dan beruntun. LED bawaan: nyala = ACTIVE, kedip = QUIET, mati = kosong. Kalibrasi slider LDR dan suhu di sidebar (nilai 0 = selalu ON saat ada orang). Jika USB putus, relay bertahan di keadaan terakhir.

## 9. Tabel uji (isi dengan hasil asli)
| Skenario | Diharapkan | Hasil |
|---|---|---|
| Satu orang bergerak | ACTIVE, ON | |
| Duduk diam 5 menit | QUIET_OCCUPIED, ON | |
| Semua keluar | VACANT, OFF | |
| Satu keluar, satu tinggal | tetap ON | |
| Masuk lagi | ON | |
| Dua orang lewat bersamaan | catat salah hitung | |
| USB dicabut | relay bertahan, dashboard peringatan | |

## 10. Laporan dan video
Laporan .docx: cover; latar belakang; tujuan dan indikator; komponen; dataset dan labeling; skema/foto rangkaian; alur sistem; logika program; hasil training; hasil pengujian; integrasi IoT+AI; pembagian peran; kendala dan solusi; pengembangan lanjutan.
Video 3–7 menit: tim dan judul → masalah → wiring → data serial → dashboard dan prediksi → relay merespons → kesimpulan.

Catatan jujur untuk laporan: LDR dan suhu dipakai sebagai aturan kendali, bukan input model. Keputusan okupansi berasal dari model, dengan pengaman ambang dan konsistensi. Tanpa sensor daya (INA219), laporkan durasi relay aktif saja, jangan klaim penghematan Wh.
