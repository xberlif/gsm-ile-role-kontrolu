#include <SoftwareSerial.h>

const char IZINLI[] = "+905xxxxxxxxx";   // yalnızca bu numara dinlenir
const byte ROLE = 8;
const byte ROLE_ACIK = LOW;              // çoğu röle kartı LOW ile çeker

SoftwareSerial gsm(2, 3);                // RX, TX
char satir[100];
byte n = 0;
bool izinli = false;

void yolla(const __FlashStringHelper* k) { gsm.println(k); delay(600); }

void cevapla(const __FlashStringHelper* metin) {
  gsm.print(F("AT+CMGS=\"")); gsm.print(IZINLI); gsm.println('"');
  delay(800);
  gsm.print(metin);
  gsm.write(26);                         // Ctrl+Z
}

void isle() {
  if (strncmp(satir, "+CMT:", 5) == 0) { // yeni SMS: gönderen bu satırdadır
    char* bas = strchr(satir, '"');
    izinli = bas && strncmp(bas + 1, IZINLI, strlen(IZINLI)) == 0 && bas[1 + strlen(IZINLI)] == '"';
    return;
  }
  if (!izinli) return;
  izinli = false;                        // yalnızca bir sonraki satır mesajdır
  if (strcasecmp(satir, "AC") == 0) {
    digitalWrite(ROLE, ROLE_ACIK);
    cevapla(F("Role acildi"));
  } else if (strcasecmp(satir, "KAPAT") == 0) {
    digitalWrite(ROLE, !ROLE_ACIK);
    cevapla(F("Role kapandi"));
  } else if (strcasecmp(satir, "DURUM") == 0) {
    if (digitalRead(ROLE) == ROLE_ACIK) cevapla(F("Role acik"));
    else cevapla(F("Role kapali"));
  }
}

void setup() {
  digitalWrite(ROLE, !ROLE_ACIK);        // açılışta röle çekmesin
  pinMode(ROLE, OUTPUT);
  gsm.begin(9600);
  delay(10000);                          // modül şebekeye bağlansın
  yolla(F("AT"));
  yolla(F("ATE0"));
  yolla(F("AT+CMGF=1"));
  yolla(F("AT+CNMI=2,2,0,0,0"));         // SMS'i doğrudan seri porta yaz
}

void loop() {
  while (gsm.available()) {
    char c = gsm.read();
    if (c == '\r') continue;
    if (c == '\n') { satir[n] = 0; if (n) isle(); n = 0; }
    else if (n < sizeof(satir) - 1) satir[n++] = c;
  }
}
