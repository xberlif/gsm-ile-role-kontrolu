# SMS ile röle kontrolü: telefondan uzaktan aç kapat

[![Kodu derle](https://github.com/xberlif/gsm-ile-role-kontrolu/actions/workflows/derle.yml/badge.svg)](https://github.com/xberlif/gsm-ile-role-kontrolu/actions/workflows/derle.yml)

Tarladaki pompa, yazlıktaki ısıtıcı ya da bahçe kapısı: İnternet yoksa en güvenilir uzaktan komut SMS'tir. İki yol var: **hazır kart** almak ya da kendiniz yapmak.

## Kendiniz yapmak

Arduino Uno üzerine SIM800C shield takılır, röle kartı D8'e bağlanır.

| Arduino Uno | Röle kartı | Kablo |
|---|---|---|
| 5V | VCC | kırmızı |
| GND | GND | siyah |
| D8 | IN | turuncu |

Kod shield'in seri hattını D7 ve D8'e değil, **D2 ve D3'e** ayarlanmış varsayar. Shield'inizde bu seçim jumper ile yapılır; farklıysa ilk satırlarda pinleri değiştirin.

**Dosya: [`gsm-ile-role-kontrolu/gsm-ile-role-kontrolu.ino`](gsm-ile-role-kontrolu/gsm-ile-role-kontrolu.ino)**

```cpp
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
```

Telefonunuzdan `AC`, `KAPAT` ya da `DURUM` yazın. Türkçe harf kullanmayın.

## Güvenlik

- **Şebeke gerilimi öldürür.** 220 V bağlantısını elektrikçiye yaptırın, röleyi kapalı kutuya koyun.
- Pompa ve ısıtıcı gibi yüklerde küçük röle **kontaktörü** sürsün, yükü doğrudan taşımasın.
- Gönderen numara taklit edilebilir. Kapı kilidi gibi kritik işlerde mesaja bir şifre de ekleyin.
- Bağlantı kopabilir. "Aç" komutundan sonra azami çalışma süresi koyun; pompa sabaha kadar çalışmasın.

## Yazının tamamı

[SMS ile röle kontrolü: telefondan uzaktan aç kapat](https://shop.konumcum.com/blog/gsm-ile-role-kontrolu) sayfasında ayrıca şunlar var:

- Hazır kart mı, kendi devreniz mi?

Diğer projeler: [github.com/xberlif](https://github.com/xberlif?tab=repositories)
