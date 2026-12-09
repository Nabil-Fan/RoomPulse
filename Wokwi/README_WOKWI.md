# RoomPulse di Wokwi

## Isi folder
| File | Fungsi |
|---|---|
| `sketch.ino` | Firmware ESP32 (sensor, penghitung pintu, relay, JSON per detik) |
| `diagram.json` | Rangkaian: ESP32, PIR, 2 IR (slide switch), LDR, DHT22, relay 2 channel, 3 LED |
| `libraries.txt` | `DHT sensor library for ESPx` |

## Pasang di Wokwi
1. wokwi.com → **New Project → ESP32** (Arduino).
2. Buka tab `diagram.json`, hapus isinya, tempel isi file ini.
3. Buka tab `sketch.ino`, hapus isinya, tempel isi file ini.
4. Library: tab **Library Manager** (ikon +) → cari `DHT sensor library for ESPx` → Add. Atau buat file `libraries.txt` dan isi seperti file ini.
5. Tekan ▶ Start. Serial Monitor di bawah.

## Yang harus muncul saat Start
```
# RoomPulse firmware | SIMULATION=1 | relay aktif-HIGH
{"t_ms":1000,"pir":0,"pir_total":0,"ir_a":0,"ir_b":0,"in_total":0,"out_total":0,"ldr_raw":...,"temperature":-1.0,...,"lamp":1,"fan":1,"mode":"A","cmd_age_s":-1}
```
`temperature` bernilai -1 selama 2 detik pertama (DHT belum dibaca), setelah itu 28.0.
LED kuning (lampu), LED cyan (kipas), dan LED hijau (status) menyala.

## Daftar uji
Ketik perintah di kotak input Serial Monitor lalu Enter.

| # | Aksi | Yang diharapkan |
|---|---|---|
| 1 | `C,0,0,V` | `lamp:0, fan:0, mode:"V"`; ketiga LED mati |
| 2 | `C,1,0,Q` | Lampu menyala, kipas mati, LED hijau berkedip |
| 3 | `C,1,1,A` | Semua menyala |
| 4 | Klik PIR → **Simulate Motion** | `pir:1` sekitar 3 detik, `pir_total` +1 |
| 5 | **Masuk**: geser IR A ke sisi GND (terhalang), lalu IR B ke sisi GND dalam 8 detik, lalu kembalikan keduanya | `in_total` +1, log `# EVENT IN` |
| 6 | **Keluar**: IR B dulu, lalu IR A | `out_total` +1, log `# EVENT OUT` |
| 7 | IR A saja terhalang lalu dilepas, tunggu lebih dari 8 detik, lalu IR B | Tidak ada hitungan (urutan kedaluwarsa) |
| 8 | Klik DHT22, geser suhu/kelembapan | `temperature` dan `humidity` ikut berubah (jeda sampai 2 detik) |
| 9 | Klik LDR, geser lux | `ldr_raw` berubah |
| 10 | `Z` | `pir_total`, `in_total`, `out_total` kembali 0 |
| 11 | `C,2,1,A` atau `halo` | Log `# ERR ...`, relay tidak berubah |

Slide switch IR: sisi pin 3 tersambung 3V3 = aman, sisi pin 1 tersambung GND = terhalang (modul IR asli juga LOW saat terhalang). Awal simulasi keduanya di posisi aman. Cara paling mudah memastikan: lihat `ir_a` / `ir_b` di JSON (1 = terhalang).

## Beda simulasi dan hardware nyata
| Hal | Wokwi (`SIMULATION 1`) | Hardware (`SIMULATION 0`) |
|---|---|---|
| Sensor suhu | DHT22 (Wokwi tidak punya DHT11) | DHT11 |
| Polaritas relay | aktif HIGH | aktif LOW (umumnya) |
| IR | Slide switch, batas urutan 8 detik | Modul IR, batas urutan 1,5 detik |
| Output serial | JSON + baris `#` diagnostik | JSON saja |
| Dioda 1N4007 | Tidak ada (LED bukan beban induktif) | Wajib dipasang paralel di kipas |

Library DHT berbeda dari `PANDUAN.md` (yang menyebut library Adafruit). Firmware ini memakai `DHT sensor library for ESPx` untuk simulasi dan hardware, sesuai rekomendasi dokumentasi Wokwi untuk ESP32. Di Arduino IDE pasang library itu dan lewati library Adafruit.

## Kalau ada masalah
| Gejala | Perbaikan |
|---|---|
| `DHTesp.h: No such file` | Library belum ditambahkan (langkah 4) |
| `lamp:1` tetapi LED lampu mati (terbalik) | Ubah `RELAY_ACTIVE_LOW` di blok `#if SIMULATION` menjadi `1` |
| Perintah tidak diproses | Format harus `C,1,0,Q`. Tanpa Enter pun diproses setelah 150 ms |
| `temperature` selalu -1 | Pastikan wire `dht:SDA` ke `esp:4` dan library terpasang |

## Pindah ke hardware nyata
1. Ubah `#define SIMULATION 1` menjadi `0`.
2. Pasang library `DHT sensor library for ESPx` di Arduino IDE.
3. Cocokkan nama field JSON dengan `collect.py` dan `app.py`. Field yang dikirim: `t_ms, pir, pir_total, ir_a, ir_b, in_total, out_total, ldr_raw, temperature, humidity, lamp, fan, mode, cmd_age_s`.
4. Ikuti uji wiring di bagian 4 `PANDUAN.md`.
