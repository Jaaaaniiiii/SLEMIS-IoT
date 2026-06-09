# SLEMIS-IoT
<p align="center">
  <img src="https://img.shields.io/badge/Status-Completed-success?style=for-the-badge" alt="Status">
  <img src="https://img.shields.io/badge/Course-MIOT-blue?style=for-the-badge" alt="Course">
  <img src="https://img.shields.io/badge/University-Telkom%20University-red?style=for-the-badge" alt="Uni">
</p>

# Abstract 
Manajemen inventaris alat secara manual di laboratorium universitas sering kali tidak efisien dan rawan terhadap kesalahan pencatatan. Penelitian ini merancang Smart Lab Equipment Monitoring and Inventory System (S-LEMIS), sebuah solusi berbasis Internet of Things (IoT) untuk mengotomatisasi pelacakan alat. Sistem ini mengintegrasikan mikrokontroler ESP8266, pembaca RFID MFRC522, LCD I2C, dan buzzer dengan platform Blynk Cloud. S-LEMIS menerapkan logika stateful toggle untuk memperbarui dan mengunci status aset ("Tersedia" atau "Dipinjam") berdasarkan pemindaian kartu fisik, sehingga mencegah reset data prematur seperti pada sistem berbasis timer. Hasil pengujian menunjukkan sinkronisasi data ke cloud berhasil berjalan secara real-time dengan delay jaringan kurang dari satu detik. Pengujian batas fisik menunjukkan threshold pembacaan sensor yang ketat, yaitu kurang dari atau sama dengan tiga jari orang dewasa (sekitar 4.5 sentimeter). Selain itu, buzzer berhasil menghasilkan variasi frekuensi audio yang berbeda sebagai indikator visual lokal untuk proses pinjam, kembali, maupun kartu ditolak. 
