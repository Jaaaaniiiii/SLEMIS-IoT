// ================= BAGIAN 1: IDENTITAS CLOUD BLYNK =================
// Tiga baris ini adalah "KTP" alatmu. Didapatkan dari Blynk Web Console.
#define BLYNK_TEMPLATE_ID "..."         // ID unik template proyekmu di server Blynk.
#define BLYNK_TEMPLATE_NAME "..."   // Nama proyek yang kamu buat di Blynk.
#define BLYNK_AUTH_TOKEN "..." // "Kunci gembok" rahasia agar ESP8266 milikmu punya izin mengirim data ke dashboard akunmu.

// ================= BAGIAN 2: PEMANGGILAN LIBRARY (PUSTAKA) =================
#include <ESP8266WiFi.h>        // Library agar mikrokontroler ESP8266 (NodeMCU) bisa menyalakan antena dan terhubung ke Wi-Fi.
#include <BlynkSimpleEsp8266.h> // Library yang berisi rumus-rumus agar ESP8266 bisa "ngobrol" dengan server Blynk Cloud.
#include <SPI.h>                // Library untuk jalur komunikasi SPI (Serial Peripheral Interface), wajib untuk sensor RFID.
#include <MFRC522.h>            // Library khusus agar mikrokontroler paham cara membaca data dari modul RFID RC522.
#include <Wire.h>               // Library jalur komunikasi I2C (Inter-Integrated Circuit), jalur khusus agar LCD cukup pakai 4 kabel.
#include <LiquidCrystal_I2C.h>  // Library untuk mengontrol teks pada layar LCD 16x2 yang menggunakan modul I2C.

// ================= BAGIAN 3: PENGATURAN PIN HARDWARE =================
#define SS_PIN 15   // Menetapkan pin SS (SDA) dari RFID dicolok ke GPIO 15 (Pin D8 di NodeMCU).
#define RST_PIN 0   // Menetapkan pin Reset dari RFID dicolok ke GPIO 0 (Pin D3 di NodeMCU).
#define BUZZER 2    // Menetapkan pin positif Buzzer dicolok ke GPIO 2 (Pin D4 di NodeMCU).

// ================= BAGIAN 4: INISIALISASI OBJEK =================
MFRC522 rfid(SS_PIN, RST_PIN);         // "Menghidupkan" objek sensor RFID dengan nama 'rfid' pada pin yang sudah diatur di atas.
LiquidCrystal_I2C lcd(0x27, 16, 2);    // "Menghidupkan" objek layar dengan nama 'lcd' beralamat I2C 0x27, ukuran 16 kolom dan 2 baris.

// ================= BAGIAN 5: STRUKTUR DATABASE LOKAL =================
struct DataKartu {                     // Membuat keranjang data bernama 'DataKartu' yang berisi 5 informasi:
  String uid;                          // 1. Nomor seri unik kartu (teks).
  String nama;                         // 2. Nama alat lab (teks).
  int statusVPin;                      // 3. Alamat Virtual Pin di Blynk untuk kotak warna status (angka V0, V2, V4).
  int nameVPin;                        // 4. Alamat Virtual Pin di Blynk untuk teks nama peminjam (angka V1, V3, V5).
  bool sedangDipinjam;                 // 5. Status sakelar memori (true/false) untuk mendeteksi alat sedang ada di lab atau dibawa.
};

// Mengisi keranjang data tadi dengan data 3 alat lab kalian (Array).
// Kondisi awal (false) berarti saat alat baru dinyalakan, semua diasumsikan masih ada di lab (belum dipinjam).
DataKartu daftar[] = {
  {"615b8617", "Osiloskop", V0, V1, false},
  {"a3d59dfc", "Power Supply", V2, V3, false},
  {"31c19455", "Function Generator", V4, V5, false}
};

int jumlahKartu = 3; // Memberitahu program bahwa total alat yang didata ada 3 buah.

// ================= BAGIAN 6: KREDENSIAL INTERNET =================
char ssid[] = "...";       // Nama Wi-Fi / Hotspot HP yang akan digunakan ESP8266.
char pass[] = "...*";  // Password dari Wi-Fi / Hotspot HP tersebut.

// ================= BAGIAN 7: VOID SETUP (DIJALANKAN SEKALI SAAT ALAT NYALA) =================
void setup() {
  Serial.begin(115200); // Membuka jalur komunikasi serial ke laptop dengan kecepatan 115200 bps (untuk melihat UID di Serial Monitor).

  SPI.begin();          // Menyalakan jalur komunikasi SPI pada ESP8266 (Otomatis mendeteksi pin D5, D6, D7, D8 untuk RFID).
  rfid.PCD_Init();      // Menginisialisasi/menyalakan pembaca kartu MFRC522 agar siap menerima scan.

  Wire.begin();         // Menyalakan jalur komunikasi I2C pada ESP8266 (Otomatis mendeteksi pin D1 dan D2 untuk LCD).
  lcd.init();           // Menginisialisasi layar LCD.
  lcd.backlight();      // Menyalakan lampu latar (backlight) pada layar LCD agar teksnya terang.

  pinMode(BUZZER, OUTPUT); // Mengatur pin Buzzer sebagai OUTPUT (keluaran sinyal listrik/suara).

  lcd.setCursor(0, 0);             // Meletakkan kursor ketikan LCD di kolom pertama (0), baris pertama (0).
  lcd.print("Blynk Connecting");   // Menuliskan teks "Blynk Connecting" di layar LCD.

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass); // Memerintahkan ESP8266 untuk konek ke Wi-Fi dan masuk ke server Blynk menggunakan Token.

  lcd.clear();                     // Menghapus seluruh teks di layar LCD.
  lcd.print("Ready to Scan...");   // Menuliskan teks bahwa alat sudah terhubung ke internet dan siap dipakai.
}

// ================= BAGIAN 8: VOID LOOP (DIJALANKAN BERULANG-ULANG TANPA HENTI) =================
void loop() {
  Blynk.run(); // Perintah SUPER WAJIB agar koneksi ESP8266 dengan server Blynk Cloud tetap terjaga secara real-time.

  // Jika tidak ada kartu baru yang menempel di sensor, ulangi loop dari awal (abaikan baris ke bawah).
  if (!rfid.PICC_IsNewCardPresent()) return; 
  // Jika kartu tidak bisa dibaca nomor serinya, ulangi loop dari awal.
  if (!rfid.PICC_ReadCardSerial()) return;

  String uid = ""; // Menyiapkan variabel kosong untuk merangkai nomor UID kartu.
  
  // Melakukan perulangan (looping) untuk membaca potongan-potongan byte nomor UID kartu.
  for (byte i = 0; i < rfid.uid.size; i++) {
    // Jika nilai byte kurang dari 10 (hex), tambahkan angka "0" di depannya agar formatnya rapi.
    uid += String(rfid.uid.uidByte[i] < 0x10 ? "0" : "");
    // Merangkai potongan byte kartu ke dalam format Hexadecimal (huruf dan angka).
    uid += String(rfid.uid.uidByte[i], HEX);
  }
  uid.toLowerCase(); // Mengubah semua huruf Hexadecimal menjadi huruf kecil agar mudah dicocokkan.

  Serial.println("Terdeteksi UID: " + uid); // Menampilkan UID yang berhasil terbaca ke layar laptop (Serial Monitor).

  bool found = false; // Membuat penanda (flag) sementara dengan nilai false (kartu belum ditemukan di database).

  // Membuka database `daftar` dan mengeceknya satu per satu dari alat ke-1 sampai ke-3.
  for (int i = 0; i < jumlahKartu; i++) {
    
    // Jika UID kartu yang di-scan SAMA DENGAN UID yang ada di dalam database kita:
    if (uid == daftar[i].uid) {
      lcd.clear(); // Bersihkan layar LCD.
      
      // ---------- JALUR 1: JIKA ALAT MAU DIPINJAM (Kondisi awal di memori masih false) ----------
      if (daftar[i].sedangDipinjam == false) {
        lcd.setCursor(0, 0);
        lcd.print("Alat Dipinjam:"); // Tulis di LCD baris atas.
        lcd.setCursor(0, 1);
        lcd.print(daftar[i].nama);   // Tulis nama alatnya di LCD baris bawah.

        // Perintah kirim data ke Blynk Cloud (ke pin V0/V2/V4). Angka 1 mengubah kotak menjadi MERAH (sesuai label mappingmu).
        Blynk.virtualWrite(daftar[i].statusVPin, 1); 
        // Perintah kirim teks ke Blynk Cloud (ke pin V1/V3/V5). Mengisi teks menjadi kata "Dipinjam".
        Blynk.virtualWrite(daftar[i].nameVPin, "Dipinjam");
        
        daftar[i].sedangDipinjam = true; // SANGAT PENTING: Mengunci memori status alat menjadi true (sedang di luar lab).
        Serial.println(daftar[i].nama + " Status: Dipinjam (Teks: Dipinjam)");
        
        // Menyalakan Active Buzzer (mengalirkan listrik HIGH).
        digitalWrite(BUZZER, HIGH);
        delay(150);                 // Menunggu 150 milidetik (Bunyi Bip pendek 1x).
        digitalWrite(BUZZER, LOW);  // Mematikan Buzzer (menghentikan listrik LOW).
      } 
      // ---------- JALUR 2: JIKA ALAT MAU DIKEMBALIKAN (Kondisi memori saat ini sedang true) ----------
      else {
        lcd.setCursor(0, 0);
        lcd.print("Dikembalikan:"); // Tulis di LCD baris atas.
        lcd.setCursor(0, 1);
        lcd.print(daftar[i].nama);  // Tulis nama alatnya di LCD baris bawah.

        // Perintah kirim data ke Blynk Cloud (ke pin V0/V2/V4). Angka 0 mengubah kotak menjadi HIJAU kembali.
        Blynk.virtualWrite(daftar[i].statusVPin, 0); 
        // Perintah kirim teks ke Blynk Cloud (ke pin V1/V3/V5). Mengembalikan teks menjadi "Tersedia".
        Blynk.virtualWrite(daftar[i].nameVPin, "Tersedia");
        
        daftar[i].sedangDipinjam = false; // Mengembalikan memori status alat menjadi false (sudah aman di dalam lab).
        Serial.println(daftar[i].nama + " Status: Kembali/Ready (Teks: Tersedia)");
        
        // Menyalakan Buzzer dengan pola Double-Beep (Bip-Bip).
        digitalWrite(BUZZER, HIGH); delay(100); digitalWrite(BUZZER, LOW); // Bunyi bip pertama.
        delay(100); // Jeda diam sejenak.
        digitalWrite(BUZZER, HIGH); delay(100); digitalWrite(BUZZER, LOW); // Bunyi bip kedua.
      }

      found = true; // Menandai bahwa kartu yang di-scan valid dan dikenali.
      break;        // Menghentikan pencarian di database karena alat sudah ketemu (hemat tenaga prosesor).
    }
  }

  // ---------- JALUR 3: JIKA KARTU TIDAK TERDAFTAR DI DATABASE ----------
  if (!found) {
    lcd.clear(); // Bersihkan LCD.
    lcd.print("Unknown Tools!"); // Tampilkan pesan bahwa kartu/alat tidak valid.
    lcd.setCursor(0, 1);
    lcd.print(uid);              // Tampilkan nomor kartu yang salah agar mudah dicatat oleh admin.

    digitalWrite(BUZZER, HIGH);  
    delay(600);                  // Menyalakan Buzzer sangat panjang (600 milidetik) sebagai tanda Error/Peringatan.
    digitalWrite(BUZZER, LOW);
  }

  delay(3000);  // Jeda selama 3 detik untuk menahan teks status di layar LCD agar sempat dibaca oleh pengguna.

  lcd.clear();                   // Bersihkan layar LCD.
  lcd.print("Ready to Scan..."); // Kembalikan ke tampilan standby.

  rfid.PICC_HaltA();             // Perintah agar sensor berhenti membaca kartu yang SAMA jika belum diangkat dari sensor.
  rfid.PCD_StopCrypto1();        // Menghentikan enkripsi pembacaan memori pada kartu RFID.
}
