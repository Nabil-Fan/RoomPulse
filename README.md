# RoomPulse
## Sistem Manajemen Energi Ruangan Berbasis IoT dan Machine Learning

> **Ringkasan satu kalimat:** RoomPulse memantau aktivitas dan pola keluar-masuk orang di sebuah ruangan menggunakan sensor, mengklasifikasikan kondisi ruangan dengan machine learning, lalu mengendalikan lampu dan kipas secara otomatis agar perangkat tidak terus menggunakan listrik ketika ruangan sudah kosong.

---

## 1. Gambaran umum proyek

RoomPulse adalah prototipe sistem pengelolaan energi untuk ruangan bersama, misalnya ruang diskusi, ruang rapat, ruang belajar, atau ruang organisasi.

Masalah yang ingin diselesaikan sederhana, tetapi sering terjadi: seseorang selesai menggunakan ruangan dan pergi, sedangkan lampu atau kipas tetap menyala. Pada situasi lain, seseorang masih berada di dalam ruangan tetapi sedang duduk diam. Jika sistem hanya mengandalkan sensor gerak dan timer, perangkat berisiko dimatikan padahal ruangan belum benar-benar kosong.

RoomPulse berusaha membedakan tiga keadaan:

1. **ACTIVE** — ruangan sedang digunakan dan terdapat aktivitas.
2. **QUIET_OCCUPIED** — masih ada orang di ruangan, tetapi aktivitas geraknya rendah atau orang sedang duduk diam.
3. **VACANT** — tidak ada orang di ruangan.

Sensor mengumpulkan informasi tentang gerakan, lintasan pintu, cahaya, suhu, dan kelembapan. Data tersebut dikirim ke komputer untuk diproses. Model machine learning mempelajari pola data dan memperkirakan keadaan ruangan. Hasil prediksi kemudian dikirim kembali ke ESP32 untuk mengendalikan relay yang terhubung ke lampu dan kipas.

Fokus RoomPulse bukan sekadar membuat perangkat menyala dan mati otomatis. Fokusnya adalah **mengurangi energi yang terbuang tanpa mematikan perangkat ketika ruangan masih digunakan**.

## 2. Masalah yang melatarbelakangi

Di banyak ruangan bersama, penggunaan lampu dan kipas tidak selalu mengikuti keberadaan orang. Beberapa contoh situasinya:

- Pengguna meninggalkan ruangan setelah rapat, tetapi lupa mematikan lampu.
- Seseorang keluar sebentar, sedangkan orang lain masih berada di dalam ruangan.
- Satu orang masih duduk membaca atau bekerja tanpa banyak bergerak.
- Ruangan kosong, tetapi kipas dan lampu tetap menyala karena tidak ada orang yang memeriksa.

Sistem otomatis sederhana biasanya menggunakan aturan seperti: jika PIR tidak mendeteksi gerakan selama lima menit, matikan lampu. Cara ini memang mudah dibuat, tetapi memiliki kelemahan. PIR mendeteksi perubahan gerakan, bukan memastikan keberadaan manusia. Seseorang yang duduk diam dapat tidak memicu PIR selama beberapa waktu.

Karena itu, RoomPulse tidak hanya melihat apakah ada gerakan pada saat ini. Sistem juga memperhatikan **riwayat aktivitas dan urutan peristiwa masuk-keluar melalui pintu**.

### Dampak yang ingin dicapai

- Mengurangi durasi lampu dan kipas menyala ketika ruangan kosong.
- Mengurangi ketergantungan pada pengguna untuk selalu mematikan perangkat secara manual.
- Menghindari perangkat mati ketika masih ada orang di ruangan.
- Menyediakan catatan kondisi ruangan dan penggunaan energi yang dapat dianalisis.

RoomPulse merupakan prototipe penghematan energi pada satu ruangan uji. Hasil prototipe tidak boleh langsung diklaim sebagai penghematan untuk seluruh gedung atau semua jenis ruangan.

## 3. Mengapa proyek ini menggunakan IoT?

IoT (*Internet of Things*) adalah pendekatan yang menghubungkan perangkat fisik—misalnya sensor, mikrokontroler, dan aktuator—dengan sistem komputer agar data dapat dikirim, dipantau, dan digunakan untuk mengambil tindakan.

Dalam RoomPulse:

- Sensor membaca keadaan fisik ruangan.
- ESP32 mengumpulkan pembacaan sensor.
- Data dikirim ke komputer melalui komunikasi Serial USB atau Wi-Fi.
- Komputer memproses data dan menjalankan model machine learning.
- Hasil keputusan dikirim kembali ke ESP32.
- ESP32 mengendalikan relay untuk mengubah keadaan lampu dan kipas.

Dengan demikian, proyek ini memiliki alur IoT dua arah: data bergerak dari perangkat menuju sistem pemrosesan, sedangkan perintah kendali bergerak kembali dari sistem pemrosesan menuju perangkat.

## 4. Mengapa menggunakan machine learning?

Bagian machine learning (ML) bukan sekadar tambahan agar proyek terlihat menggunakan AI. ML digunakan untuk mempelajari hubungan beberapa sinyal sensor yang berubah dari waktu ke waktu.

Satu pembacaan PIR yang tidak aktif belum cukup untuk menyimpulkan bahwa ruangan kosong. Sistem perlu mempertimbangkan informasi lain, seperti:

- Berapa kali PIR terpicu dalam beberapa jendela waktu.
- Berapa lama sejak gerakan terakhir terdeteksi.
- Apakah ada orang yang baru saja melewati pintu.
- Apakah lintasan terakhir menunjukkan orang masuk atau keluar.
- Berapa perkiraan jumlah orang yang masih berada di ruangan berdasarkan catatan lintasan pintu.
- Bagaimana perubahan aktivitas dalam beberapa menit terakhir.

Kombinasi informasi ini dapat membentuk pola yang lebih beragam daripada satu ambang batas sensor. Random Forest Classifier akan dilatih menggunakan contoh data yang sudah diberi label berdasarkan kondisi ruangan yang diamati secara langsung.

### Apa yang dipelajari model?

Model mempelajari hubungan antara fitur-fitur sensor dan salah satu dari tiga kelas kondisi ruangan:

| Label | Arti | Contoh keadaan sebenarnya |
|---|---|---|
| `ACTIVE` | Ada orang dan aktivitas penggunaan terdeteksi | Orang berjalan, berpindah tempat, atau beraktivitas di ruangan |
| `QUIET_OCCUPIED` | Ada orang, tetapi aktivitas geraknya rendah | Seseorang duduk membaca atau mengerjakan tugas |
| `VACANT` | Tidak ada orang di ruangan | Semua orang sudah meninggalkan ruangan |

Label ditentukan berdasarkan pengamatan nyata saat pengumpulan data. Label tidak boleh dibuat hanya dengan menyalin keputusan dari aturan sensor yang nantinya ingin dibandingkan dengan ML.

### Mengapa Random Forest?

Random Forest adalah algoritma klasifikasi yang membentuk sejumlah decision tree dan menggabungkan hasilnya. Algoritma ini cocok sebagai model awal karena:

- Bisa digunakan untuk klasifikasi tiga kelas.
- Dapat mempelajari kombinasi fitur numerik dan kategori yang telah dikodekan.
- Tidak mewajibkan penskalaan fitur seperti beberapa algoritma lain.
- Relatif mudah dilatih dan dievaluasi dengan Scikit-learn.
- Dapat memberikan probabilitas prediksi melalui `predict_proba`.

Random Forest bukan otomatis model terbaik. Hasilnya tetap harus dibandingkan dengan baseline yang sederhana, misalnya aturan PIR + timer. Jika model ML tidak memberikan manfaat yang terukur dibandingkan baseline, klaim bahwa ML diperlukan harus dievaluasi kembali.

## 5. Peran setiap perangkat

### Komponen utama

| Komponen | Peran dalam RoomPulse | Catatan |
|---|---|---|
| ESP32 DevKit / board ESP32 biasa | Membaca sensor, mengirim data, menerima keputusan, dan mengendalikan relay | Menjadi pengendali utama pada rancangan tanpa kamera |
| PIR | Mendeteksi aktivitas gerakan di dalam ruangan | Tidak digunakan sebagai satu-satunya penentu okupansi |
| Dua sensor IR obstacle | Mendeteksi urutan lintasan di pintu untuk memperkirakan arah masuk atau keluar | Satu sensor saja tidak dapat menentukan arah dengan andal |
| LDR | Mengukur intensitas cahaya relatif di ruangan | Dapat membantu menentukan apakah lampu dibutuhkan; perlu kalibrasi relatif |
| DHT11 | Mengukur suhu dan kelembapan | Data pendukung untuk pengaturan kipas, bukan sensor okupansi |
| Relay 2 channel 5V | Mengendalikan dua beban, misalnya lampu dan kipas | Untuk demo awal gunakan beban DC tegangan rendah |
| Komputer/laptop | Menjalankan Python, model ML, penyimpanan data, dan Streamlit | Menjadi tempat inferensi model |

### Komponen tambahan yang disarankan

| Komponen tambahan | Alasan |
|---|---|
| Satu modul IR obstacle tambahan jika saat ini baru tersedia satu | Membuat sepasang sensor untuk membaca urutan A→B atau B→A pada pintu |
| Sensor pengukur tegangan/arus DC, misalnya INA219 yang sesuai dengan beban | Mengukur konsumsi daya agar penghematan energi dapat dihitung dalam Wh |
| Lampu DC dan kipas DC tegangan rendah | Beban uji yang lebih aman dan mudah dikendalikan saat demonstrasi |
| Catu daya yang sesuai untuk beban dan relay | Menjaga rangkaian stabil |

### Bagaimana dengan ESP32-CAM?

Versi inti RoomPulse **tidak menggunakan kamera atau computer vision**. Computer vision bersifat opsional dalam brief proyek dan tidak perlu ditambahkan jika tidak memberikan peningkatan fungsi yang sebanding dengan kompleksitasnya.

Jika perangkat yang tersedia adalah ESP32 DevKit biasa dan modul kamera ESP32-CAM terpisah, gunakan ESP32 DevKit untuk pengendali utama dan simpan ESP32-CAM sebagai perangkat cadangan/pengembangan. Board ESP32-CAM memiliki keterbatasan GPIO karena beberapa pin digunakan oleh kamera dan fungsi board lainnya.

Jika yang tersedia ternyata hanya board ESP32-CAM, board tersebut mungkin dapat dipakai sebagai pengendali tanpa mengaktifkan kameranya, tetapi pemetaan GPIO, ADC, dan koneksi sensor harus dirancang ulang terlebih dahulu. Jangan mengasumsikan semua sensor dapat langsung disambungkan ke pin yang tersedia.

## 6. Bagaimana dua sensor IR membaca arah orang?

Dua sensor IR dipasang berurutan di pintu dan diberi nama Sensor A dan Sensor B.

- Jika Sensor A mendeteksi objek lebih dahulu, kemudian Sensor B, sistem menganggap lintasan sebagai **masuk**.
- Jika Sensor B mendeteksi lebih dahulu, kemudian Sensor A, sistem menganggap lintasan sebagai **keluar**.

Contoh:

```text
A lalu B  -> orang masuk
B lalu A  -> orang keluar
```

Sistem dapat memperbarui perkiraan jumlah orang:

```text
perkiraan_orang = jumlah_masuk - jumlah_keluar
```

Untuk memulai satu sesi pengujian, ruangan sebaiknya dipastikan kosong dan penghitung dimulai dari nol. Setiap peristiwa masuk menambah penghitung, sedangkan setiap peristiwa keluar menguranginya.

Penghitung ini bukan kebenaran mutlak. Sensor dapat gagal membaca lintasan, dua orang dapat melewati pintu bersamaan, atau orang dapat bergerak berdekatan. Karena itu, sistem harus diuji pada situasi tersebut. Nilai penghitung adalah estimasi berbasis sensor, bukan jumlah orang yang pasti.

## 7. Cara kerja sistem dari awal sampai akhir

### Tahap 1 — Membaca sensor

ESP32 membaca:

- status dan peristiwa PIR;
- status Sensor IR A dan IR B;
- nilai analog LDR;
- suhu dan kelembapan dari DHT11.

Peristiwa sensor diberi cap waktu agar urutannya dapat dianalisis.

### Tahap 2 — Mengirimkan data

ESP32 mengirim data ke laptop. Untuk tahap pengembangan awal, komunikasi **Serial USB** disarankan karena lebih mudah diuji dan tidak membutuhkan konfigurasi broker jaringan. Setelah stabil, komunikasi dapat dikembangkan ke MQTT atau HTTP melalui Wi-Fi.

Contoh data mentah dalam format JSON per baris:

```json
{
  "timestamp": "2026-12-08T14:30:10",
  "pir": 1,
  "ir_a": 0,
  "ir_b": 1,
  "ldr_raw": 420,
  "temperature": 29.0,
  "humidity": 65.0
}
```

Angka di atas hanya contoh format, bukan hasil pembacaan perangkat.

### Tahap 3 — Membentuk fitur

Laptop menyimpan riwayat data dalam beberapa jendela waktu. Dari riwayat tersebut, Python menghitung fitur yang akan digunakan model.

Contoh fitur:

| Nama fitur | Penjelasan |
|---|---|
| `pir_count_10s` | Jumlah trigger PIR selama 10 detik terakhir |
| `pir_count_60s` | Jumlah trigger PIR selama 60 detik terakhir |
| `pir_count_300s` | Jumlah trigger PIR selama 5 menit terakhir |
| `seconds_since_motion` | Waktu sejak gerakan terakhir terdeteksi |
| `entry_count_60s` | Jumlah lintasan masuk selama 60 detik terakhir |
| `exit_count_60s` | Jumlah lintasan keluar selama 60 detik terakhir |
| `seconds_since_door_event` | Waktu sejak lintasan pintu terakhir |
| `estimated_occupancy` | Estimasi jumlah orang dari penghitung masuk-keluar |
| `door_direction_last` | Arah lintasan terakhir: masuk, keluar, atau tidak ada |
| `ldr_mean_60s` | Rata-rata pembacaan LDR selama 60 detik |
| `temperature` | Suhu saat pengamatan |
| `humidity` | Kelembapan saat pengamatan |
| `hour` / `day_of_week` | Informasi waktu pengamatan |

Jendela waktu harus dihitung dengan cara yang sama pada saat pelatihan dan saat sistem berjalan langsung (*live inference*). Perbedaan perhitungan fitur antara training dan live dapat menyebabkan model terlihat bagus pada pengujian offline tetapi buruk saat demonstrasi.

DHT11 dan LDR dapat menjadi fitur pendukung, tetapi tidak harus dipaksakan ke model okupansi. Jika hasil pengujian menunjukkan keduanya tidak membantu klasifikasi okupansi, keduanya cukup digunakan untuk pengaturan lampu/kipas atau ditampilkan di dashboard.

### Tahap 4 — Model memprediksi keadaan ruangan

Model Random Forest menerima satu baris fitur dan menghasilkan:

- kelas prediksi: `ACTIVE`, `QUIET_OCCUPIED`, atau `VACANT`;
- probabilitas untuk setiap kelas.

Contoh keluaran ilustratif:

```text
ACTIVE          : 0.08
QUIET_OCCUPIED  : 0.12
VACANT          : 0.80

Prediksi kelas: VACANT
```

Probabilitas tersebut adalah contoh tampilan, bukan hasil model yang sudah dilatih.

### Tahap 5 — Mengirim keputusan ke ESP32

Python mengirim perintah kembali ke ESP32 melalui Serial USB. ESP32 mengatur relay sesuai keputusan sistem.

### Tahap 6 — Mengendalikan perangkat

Aturan kendali yang diusulkan:

| Prediksi ML | Kendali lampu | Kendali kipas |
|---|---|---|
| `ACTIVE` | Tetap tersedia; LDR membantu menentukan apakah cahaya tambahan diperlukan | Dapat dinyalakan sesuai kebutuhan suhu dan penggunaan ruangan |
| `QUIET_OCCUPIED` | Jangan dimatikan hanya karena tidak ada gerakan | Jangan dimatikan hanya karena tidak ada gerakan; sesuaikan dengan kebutuhan suhu |
| `VACANT` dengan keyakinan memadai dan konsisten | Matikan | Matikan |

Kendali perangkat dipicu oleh prediksi okupansi ML, sedangkan LDR dan DHT11 dapat menjadi informasi pendukung untuk kebutuhan lampu dan kipas.

Agar tidak terjadi *false shutdown*, jangan mematikan relay hanya karena satu prediksi `VACANT`. Sebagai rancangan awal, sistem dapat mensyaratkan probabilitas `VACANT` melewati nilai ambang yang diuji dan prediksi tersebut muncul secara konsisten pada beberapa siklus. Nilai ambang seperti 0,85 hanya titik awal eksperimen, bukan angka final yang boleh dipilih tanpa evaluasi.

Jika komunikasi laptop–ESP32 terputus atau data sensor tidak valid, sistem sebaiknya tidak menjalankan perintah mematikan perangkat berdasarkan status kosong yang belum terkonfirmasi. Status gangguan perlu ditampilkan pada dashboard.

## 8. Dataset: dari mana data ML berasal?

Dataset dikumpulkan sendiri dari sensor yang terpasang pada ruangan uji. Setiap baris dataset mewakili satu interval pengamatan, bukan satu orang.

### Target jumlah data

Persyaratan tugas yang telah disampaikan adalah minimal 150 baris dengan sedikitnya tiga label. Untuk memberi ruang evaluasi yang lebih baik, target awal yang disarankan adalah **300–600 baris**, dengan usahakan distribusi kelas tidak terlalu timpang.

Target tersebut bukan jaminan model akan bagus. Variasi sesi dan kualitas label lebih penting daripada hanya memperbanyak baris yang hampir sama.

### Sesi pengambilan data

Kumpulkan data dalam sekitar 6–10 sesi yang terpisah. Variasikan:

- jumlah orang di dalam ruangan;
- orang yang aktif bergerak;
- orang yang duduk diam;
- orang masuk dan keluar;
- satu orang keluar sementara orang lain tetap tinggal;
- waktu dan kondisi pencahayaan yang berbeda.

### Pelabelan ground truth

Selama pengambilan data, satu anggota tim mencatat kondisi sebenarnya berdasarkan pengamatan langsung:

- `ACTIVE`: ada orang dan ruangan sedang digunakan dengan aktivitas gerak;
- `QUIET_OCCUPIED`: ada orang tetapi aktivitas gerak rendah;
- `VACANT`: tidak ada orang.

Jangan membuat label secara otomatis dengan menyalin aturan PIR atau penghitung pintu. Label harus mewakili keadaan sebenarnya yang diamati, sehingga model dapat diuji apakah sensor memang cukup informatif untuk mengenali keadaan tersebut.

### Contoh struktur dataset

| timestamp | session_id | pir_count_60s | seconds_since_motion | entry_count_60s | exit_count_60s | estimated_occupancy | ldr_mean_60s | temperature | humidity | label |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---|
| 14:00:10 | S01 | 5 | 3 | 1 | 0 | 1 | 420 | 29.0 | 65 | ACTIVE |
| 14:01:10 | S01 | 0 | 55 | 0 | 0 | 1 | 418 | 29.1 | 65 | QUIET_OCCUPIED |
| 14:02:10 | S01 | 0 | 115 | 0 | 1 | 0 | 419 | 29.1 | 65 | VACANT |

Isi tabel hanya ilustrasi. Nilai final harus berasal dari pengukuran sebenarnya.

## 9. Pelatihan dan evaluasi machine learning

### Alur pelatihan

1. Membaca dataset CSV.
2. Memeriksa nilai kosong, duplikasi, dan ketidakseimbangan kelas.
3. Memisahkan fitur dan label.
4. Memisahkan data pelatihan dan pengujian berdasarkan `session_id`.
5. Melatih Random Forest Classifier.
6. Menghasilkan prediksi pada data yang tidak digunakan saat training.
7. Menghitung metrik evaluasi dan membuat confusion matrix.
8. Menyimpan model agar dapat dipakai pada inferensi langsung.

### Mengapa split harus berdasarkan sesi?

Jangan hanya mengacak seluruh baris lalu membaginya menjadi training dan testing. Baris dari jendela waktu yang berdekatan sangat mirip. Jika sebagian masuk training dan sebagian lain masuk testing, hasil evaluasi dapat terlihat terlalu bagus karena model telah melihat pola yang hampir sama.

Gunakan `GroupKFold` atau `GroupShuffleSplit` dengan `session_id` sebagai grup. Dengan begitu, sesi pengujian tidak ikut digunakan untuk melatih model.

### Metrik evaluasi

| Metrik | Tujuan |
|---|---|
| Accuracy | Proporsi seluruh prediksi yang benar |
| Precision per kelas | Seberapa tepat prediksi untuk suatu kelas |
| Recall per kelas | Seberapa banyak contoh kelas tersebut berhasil ditemukan |
| F1-score per kelas | Keseimbangan precision dan recall |
| Confusion matrix | Memperlihatkan pasangan kelas yang sering tertukar |

Kesalahan paling berbahaya adalah ketika ruangan sebenarnya `QUIET_OCCUPIED` tetapi model memprediksi `VACANT`, karena kesalahan tersebut dapat mematikan lampu atau kipas saat orang masih berada di dalam ruangan.

Karena itu, jangan hanya mengejar accuracy keseluruhan. Perhatikan recall `QUIET_OCCUPIED`, kesalahan `QUIET_OCCUPIED → VACANT`, dan tingkat *false shutdown*.

### Bandingkan ML dengan baseline

Agar alasan penggunaan ML dapat dipertanggungjawabkan, bandingkan RoomPulse dengan metode sederhana, misalnya:

- PIR + timer tetap lima menit;
- penghitung orang dari urutan sensor pintu dengan aturan dasar.

Bandingkan kedua metode pada skenario pengujian yang sama. Catat ketepatan status ruangan, kejadian perangkat mati ketika masih ada orang, waktu respons, dan energi yang digunakan.

## 10. Cara membuktikan energi benar-benar dihemat

Model yang akurat belum otomatis berarti listrik yang dihemat. Penghematan harus diukur dari konsumsi beban.

Untuk prototipe DC tegangan rendah, gunakan modul pengukur tegangan dan arus yang sesuai—misalnya INA219 jika rating arus dan tegangannya cocok dengan beban. Catat daya terhadap waktu lalu hitung energi dalam Wh.

Rumus dasar:

```text
Energi (Wh) = jumlah dari [daya (W) × durasi (jam)]

Penghematan (%) =
  (Energi baseline - Energi RoomPulse) / Energi baseline × 100%
```

Lakukan pengujian baseline dan RoomPulse dengan skenario penggunaan, beban, dan durasi yang sebanding.

Contoh pengujian:

1. Jalankan skenario penggunaan ruangan dengan metode PIR + timer.
2. Catat konsumsi energi.
3. Ulangi skenario yang sama dengan RoomPulse.
4. Catat konsumsi energi.
5. Bandingkan Wh, kejadian salah mati, dan waktu perangkat menyala setelah ruangan kosong.

Jika belum mempunyai alat pengukur energi, tim hanya boleh melaporkan indikator pengganti seperti durasi relay aktif. Jangan menyebutnya sebagai pengukuran penghematan energi aktual.

## 11. Dashboard Streamlit

Dashboard digunakan untuk memperlihatkan kondisi sistem kepada pengguna dan juri.

Tampilan yang disarankan:

1. **Status ruangan saat ini** — ACTIVE, QUIET_OCCUPIED, atau VACANT.
2. **Probabilitas prediksi** — tingkat keyakinan model untuk setiap kelas.
3. **Data sensor real-time** — PIR, IR A/B, LDR, suhu, dan kelembapan.
4. **Status aktuator** — lampu dan kipas ON/OFF.
5. **Grafik histori** — perubahan status ruangan atau aktivitas PIR dari waktu ke waktu.
6. **Grafik konsumsi energi** — daya dan energi jika sensor pengukur daya sudah dipasang.
7. **Status koneksi** — apakah ESP32 terhubung dan data terakhir diterima.

Dashboard bukan inti keputusan ML. Dashboard menampilkan data dan hasil keputusan yang diproses sistem.

## 12. Skenario pengujian utama

Sebelum demo akhir, uji setidaknya skenario berikut:

| Skenario | Kondisi | Hasil yang diharapkan |
|---|---|---|
| 1 | Satu orang bergerak di dalam ruangan | `ACTIVE`; perangkat tetap tersedia |
| 2 | Satu orang duduk diam | `QUIET_OCCUPIED`; perangkat tidak dimatikan |
| 3 | Semua orang keluar | Sistem mengenali `VACANT` setelah peristiwa keluar terdeteksi |
| 4 | Satu orang keluar, satu orang tetap tinggal | Tidak boleh langsung dianggap `VACANT` |
| 5 | Seseorang masuk kembali setelah ruangan kosong | Status kembali menjadi kondisi terpakai dan perangkat aktif sesuai kebutuhan |
| 6 | Gerakan PIR tidak terdeteksi sementara penghuni masih duduk | Sistem tidak boleh hanya mengandalkan PIR untuk mematikan perangkat |
| 7 | Koneksi laptop–ESP32 terputus | Sistem menunjukkan gangguan dan tidak melakukan pemadaman berdasarkan prediksi kosong yang tidak terkonfirmasi |
| 8 | Sensor pintu gagal membaca lintasan | Sistem mendeteksi atau mencatat ketidakpastian; hasil tidak boleh dianggap selalu benar |

### Kriteria kelayakan awal

Sebelum mengembangkan seluruh sistem, lakukan uji kelayakan kecil. Kriteria awal yang bisa dipakai:

- Klasifikasi tiga kelas menghasilkan F1-score yang layak pada sesi pengujian terpisah.
- Kesalahan `QUIET_OCCUPIED → VACANT` sangat rendah.
- Sensor dua arah mampu membaca lintasan masuk-keluar pada kondisi pengujian normal.
- Model memberikan manfaat dibandingkan baseline PIR + timer.
- Relay dapat merespons perintah tanpa koneksi terputus atau perintah ganda.

F1 sekitar 0,80 untuk setiap kelas dapat dipakai sebagai target awal eksperimen, bukan jaminan kelulusan SIC atau standar mutlak. Prioritas keselamatan adalah menekan kesalahan pemadaman ketika ruangan sebenarnya masih dihuni.

## 13. Batasan dan risiko proyek

1. **PIR tidak mendeteksi keberadaan manusia secara langsung.** Orang yang duduk diam mungkin tidak memicu sensor.
2. **IR obstacle dapat salah membaca lintasan.** Posisi, jarak, permukaan benda, pencahayaan, dan orang yang berjalan bersamaan dapat memengaruhi pembacaan.
3. **Penghitung okupansi dapat mengalami drift.** Satu lintasan yang terlewat dapat membuat jumlah orang perkiraan tidak sesuai kondisi sebenarnya.
4. **Data latihan mungkin belum mewakili penggunaan nyata.** Model yang bagus pada ruangan dan peserta tertentu belum tentu bagus pada ruangan lain.
5. **LDR mengukur intensitas relatif.** Pembacaan perlu dikalibrasi dan tidak otomatis setara dengan satuan lux.
6. **DHT11 memiliki keterbatasan akurasi.** Gunakan sebagai informasi lingkungan sederhana, bukan instrumen pengukuran presisi.
7. **Penghematan bergantung pada pola penggunaan ruangan.** Tidak semua ruangan akan memberikan penghematan yang sama.
8. **Model tidak boleh mematikan perangkat hanya berdasarkan satu prediksi yang meragukan.** Gunakan ambang keyakinan dan konsistensi prediksi yang telah diuji.

## 14. Keamanan rangkaian

Untuk prototipe dan video demo, utamakan beban DC tegangan rendah yang sesuai dengan spesifikasi relay, catu daya, kabel, dan sensor pengukur daya. Jangan menghubungkan rangkaian breadboard terbuka ke tegangan PLN.

Jika kelak menggunakan beban AC rumah tangga, pemasangan harus dilakukan dengan isolasi dan proteksi yang sesuai oleh orang yang kompeten. Jangan menjadikan eksperimen mahasiswa sebagai alasan untuk menyentuh terminal AC terbuka.

## 15. Alur pengerjaan yang disarankan

### Tahap A — Uji sensor dan rangkaian

- Uji PIR secara terpisah.
- Uji dua sensor IR untuk urutan A→B dan B→A.
- Uji relay dengan lampu dan kipas DC.
- Uji pembacaan LDR dan DHT11.
- Pastikan data sensor stabil dan dapat dibaca ESP32.

### Tahap B — Uji kelayakan dataset

- Tentukan definisi label.
- Siapkan lembar pencatatan ground truth.
- Rekam beberapa sesi dengan skenario aktif, diam, kosong, dan campuran penghuni.
- Buat fitur berbasis jendela waktu.
- Latih model awal dan evaluasi berdasarkan sesi.
- Periksa khusus kesalahan `QUIET_OCCUPIED → VACANT`.

### Tahap C — Bangun pipeline live

- ESP32 mengirim data sensor.
- Python menerima dan menyimpan data.
- Python menghitung fitur dengan fungsi yang sama seperti saat training.
- Model memberikan prediksi dan probabilitas.
- Python mengirim perintah ke ESP32.
- ESP32 mengubah status relay.

### Tahap D — Dashboard dan pengukuran energi

- Tampilkan data sensor dan prediksi secara real-time.
- Tampilkan histori status dan aktuator.
- Pasang pengukur daya DC jika tersedia.
- Bandingkan RoomPulse dengan baseline.

### Tahap E — Uji menyeluruh dan dokumentasi

- Jalankan semua skenario pengujian.
- Simpan confusion matrix dan metrik model.
- Simpan catatan konsumsi energi.
- Rekam demo dari sensor, pengiriman data, inferensi ML, dashboard, sampai relay merespons.
- Tulis batasan dan hasil yang benar-benar diperoleh; jangan mengarang hasil.

## 16. Rencana demonstrasi video 3–7 menit

Video sebaiknya memperlihatkan sistem yang benar-benar berjalan, bukan hanya slide.

1. **Pembukaan (20–30 detik):** jelaskan masalah listrik terbuang pada ruangan bersama.
2. **Rangkaian (30–45 detik):** tunjukkan ESP32, PIR, dua IR, LDR, DHT11, relay, lampu, dan kipas DC.
3. **Data sensor (30–45 detik):** tunjukkan data yang dikirim ESP32 ke laptop.
4. **Inferensi ML (45–60 detik):** tunjukkan prediksi ACTIVE, QUIET_OCCUPIED, dan VACANT beserta probabilitasnya.
5. **Uji orang diam (30–45 detik):** satu orang duduk diam dan sistem tetap mempertahankan perangkat.
6. **Uji ruangan kosong (30–45 detik):** semua orang keluar, model mengenali kondisi kosong, relay mematikan perangkat sesuai kebijakan.
7. **Uji beberapa orang (30–45 detik):** satu orang keluar sementara yang lain tinggal; sistem tidak boleh langsung mematikan perangkat.
8. **Dashboard dan evaluasi (30–60 detik):** tunjukkan grafik, confusion matrix, dan hasil perbandingan energi jika pengukuran sudah tersedia.

## 17. Pemetaan terhadap kriteria SIC

Mengacu pada bobot penilaian yang disampaikan dalam brief proyek:

| Kriteria | Bagian RoomPulse yang ditunjukkan |
|---|---|
| Ide dan relevansi | Pengurangan energi terbuang pada ruangan bersama |
| Pemilihan komponen | Fungsi PIR, dua IR, LDR, DHT11, ESP32, relay, dan pengukur daya |
| Rangkaian hardware | Sensor terhubung ke ESP32 dan relay mengendalikan beban DC |
| Kode, IoT, dan AI/ML | Akuisisi sensor, komunikasi dua arah, preprocessing, Random Forest, inferensi, dan aktuasi |
| Laporan | Desain, dataset, metode, evaluasi, pengujian, dan batasan |
| Kejelasan logika | Definisi label, fitur, ambang keputusan, dan penanganan kesalahan |
| Kontribusi tim | Pembagian tugas dan bukti pengerjaan masing-masing anggota |
| Video | Demonstrasi alur sensor → ML → relay dan hasil pengujian |

Proyek tidak otomatis memperoleh nilai tinggi hanya karena seluruh komponen disebutkan. Penilaian bergantung pada implementasi dan bukti pengujian yang benar-benar ditampilkan.

## 18. Hal yang sengaja tidak dilakukan

- Tidak menggunakan kamera atau computer vision pada versi inti.
- Tidak memaksa semua sensor menjadi fitur model apabila tidak memberikan informasi berguna.
- Tidak mengklaim model dapat mengetahui keberadaan orang secara sempurna.
- Tidak menggunakan data buatan sebagai pengganti dataset sensor nyata.
- Tidak membagi data secara acak jika baris-baris dari sesi yang sama saling berdekatan.
- Tidak mengklaim penghematan energi aktual tanpa pengukuran daya.
- Tidak mengklaim dapat memprediksi kerusakan atau pola masa depan yang belum diuji.

## 19. Ringkasan keputusan desain

| Aspek | Keputusan rancangan saat ini |
|---|---|
| Nama proyek | RoomPulse |
| Fokus masalah | Energi lampu dan kipas terbuang saat ruangan kosong |
| Jenis sistem | IoT + Machine Learning |
| Computer vision | Tidak digunakan pada versi inti |
| Sensor utama okupansi | PIR dan dua sensor IR di pintu |
| Sensor pendukung | LDR dan DHT11 |
| Mikrokontroler | ESP32 DevKit sebagai pilihan utama |
| Model awal | Random Forest Classifier |
| Kelas target | ACTIVE, QUIET_OCCUPIED, VACANT |
| Pemrosesan ML | Python di laptop |
| Komunikasi awal | Serial USB dua arah |
| Aktuator | Relay 2 channel untuk lampu dan kipas DC |
| Dashboard | Streamlit |
| Dataset | CSV dari pengukuran sensor nyata dengan label pengamatan |
| Evaluasi | Metrik klasifikasi, false shutdown, baseline PIR + timer, dan energi Wh |

## 20. Kesimpulan

RoomPulse dirancang untuk membantu mengurangi energi yang terbuang pada ruangan bersama dengan mengenali apakah ruangan sedang aktif digunakan, masih dihuni tetapi tenang, atau benar-benar kosong.

PIR menyediakan informasi gerakan. Dua sensor IR memberikan urutan lintasan pintu untuk memperkirakan orang masuk dan keluar. LDR dan DHT11 menyediakan informasi lingkungan untuk mendukung pengendalian lampu dan kipas. ESP32 mengumpulkan data dan menjalankan perintah aktuator, sedangkan Python menjalankan preprocessing, model Random Forest, evaluasi, dan dashboard.

Nilai utama proyek terletak pada integrasi menyeluruh: data sensor nyata dikumpulkan, diberi label, dipakai untuk melatih model, digunakan dalam prediksi langsung, lalu hasil prediksi memengaruhi perangkat fisik. Keberhasilan proyek harus dibuktikan dengan evaluasi model yang jujur, rendahnya kesalahan pemadaman saat ruangan masih dihuni, dan pengukuran konsumsi energi dibandingkan baseline.

**Status:** dokumen ini merupakan rancangan konseptual dan teknis awal. Pin GPIO, wiring final, parameter model, ambang probabilitas, dan hasil performa harus ditetapkan setelah tipe board ESP32, karakteristik sensor, dan hasil uji perangkat benar-benar diketahui.
