# Hardver

**A felhasználó lapja: Sunton „CYD” ESP32-3248S035** (hátoldalon „ESP32-035” felirat, 3.5", ST7796, rezisztív touch).
Kívülről szinte azonos a lcdwiki E32R35T-vel, de a csatlakozói mások! Az E32R35T és a 2.8" E32R28T továbbra is támogatott, külön .bin-nel.

## 3.5" Sunton ESP32-3248S035 („ESP32-035”) – a felhasználó lapja

Csatlakozók (a lap felirata szerint):

| Csatlakozó | Lábak |
|---|---|
| P1 (1,25 mm 4P) | +5V, TX (IO1), RX (IO3), GND — soros port + 5 V tápbemenet. **A CAN modulhoz NEM használjuk!** |
| P3 (1,25 mm 4P) | GND, IO35, IO22, IO21 |
| CN1 (1,25 mm 4P) | GND, IO22, IO21, 3.3V |

| Funkció | ESP32 láb |
|---|---|
| LCD (ST7796) SCK / MOSI / MISO / DC / CS / háttérfény | 14 / 13 / 12 / 2 / 15 / 27 |
| Touch (XPT2046) CS / IRQ (közös SPI) | 33 / 36 |
| RGB LED R / G / B | 4 / 16 / 17 (LOW = világít) |
| Hangszóró | 26 |
| Fényérzékelő (LDR) | 34 |

### CAN modul bekötése (ESP32-3248S035)

| SN65HVD230 modul | Csatlakozó | ESP32 láb |
|---|---|---|
| TX | P3 vagy CN1: IO22 | 22 |
| RX | P3: IO35 | 35 (csak bemenet) |
| 3.3V | CN1: 3.3V | – |
| GND | P3 vagy CN1: GND | – |

Szabadon marad: IO21 (P3/CN1) — később rezgőmotor vagy keretfelismerés.
Pin kiosztások forrása: lcdwiki.com (3.5inch / 2.8inch ESP32-32E Display).

## 3.5" ESP32-32E (E32R35T, lcdwiki) – másik lapváltozat

| Funkció | ESP32 láb |
|---|---|
| LCD (ST7796U, 320×480) SCK / MOSI / MISO / DC / CS | 14 / 13 / 12 / 2 / 15 |
| LCD háttérfény | **27** (magas = be) |
| LCD RST | EN (közös az ESP32 resettel) |
| Touch (XPT2046) CS / IRQ | 33 / 36, SCK/MOSI/MISO **közös az LCD-vel** |
| RGB LED R / G / B | 22 / 16 / 17 (közös anód, LOW = világít) |
| Hangszóró engedélyezés / jel | 4 (LOW = be) / 26 |
| BOOT gomb | 0 |
| I2C csatlakozó (1,25 mm 4P) | SCL = IO25, SDA = IO32 |
| Expand bemenetek (1,25 mm **2P**) | IO35, IO39 (csak bemenet) — **táp és GND nincs rajta** |
| SD kártya | 5, 18, 19, 23 (nem használjuk) |
| Fényérzékelő (R21, SMD fotoellenállás) | **IO34** (a felhasználó lapján kimérve; a gyártói leírás akku ADC-nek írja). Szobafényben 0, csak erős sötétben ad jelet (akár maxig) → gyakorlatilag éjjel/nappal váltó. A firmware betanításkor méri ki |

### CAN modul bekötése (3.5")

| SN65HVD230 modul | Lap csatlakozó | ESP32 láb |
|---|---|---|
| TX | I2C csatlakozó **SCL** | **25** |
| RX | Expand **IO35** | **35** |
| 3.3V | I2C csatlakozó 3,3 V lába (**a lap feliratán ellenőrizni!** A gyártói leírás nem adja meg) | – |
| GND | I2C csatlakozó GND (felirat szerint) | – |

- Egyenes bekötés: modul TX → IO25, modul RX → IO35.
- Az I2C csatlakozó 4P; a gyártói leírás csak az SDA (IO32) és SCL (IO25) lábat adja meg, a 3,3 V / GND-t a lap feliratán kell ellenőrizni. A sorrendet a feliratról olvasd le, ne a kábelszínekből.
- **A CAN modult (SN65HVD230) csak 3,3 V-ról szabad táplálni.** 5 V-ról az RX kimenete 5 V-os jelet adna az IO35-re, ami az ESP32-t károsíthatja. Az UART csatlakozót (rajta 5 V / VIN lehet) ne használd a modulhoz.
- Szabadon marad: IO32 (I2C SDA) és IO39 (Expand). Ezek jók lesznek később módváltó kapcsolónak / keretfelismerő Hall-szenzornak (az IO39 csak bemenet).

## 2.8" ESP32-32E (E32R28T) – másodlagos

| Funkció | ESP32 láb |
|---|---|
| LCD (ILI9341V; az E32R28T-1-en ST7789) SCK / MOSI / MISO / DC / CS | 14 / 13 / 12 / 2 / 15 |
| LCD háttérfény | 21 |
| Touch (XPT2046) SCK / MOSI / MISO / CS / IRQ | 25 / 32 / 39 / 33 / 36 (külön busz) |
| RGB LED, hang, BOOT | mint a 3.5"-on |
| CAN TX / RX | 27 (SPI csatl. CS) / 35 (Expand) |

## Flash partíciók

`min_spiffs.csv` (v0.7.1-től): 2 × 1,9 MB alkalmazás (OTA), 128 kB SPIFFS. Az NVS (beállítások) a 0x9000 címen van, mint a korábbi `default.csv`-ben, ezért a váltáskor a beállítások megmaradnak. Partíciós tábla csak kábeles (`FULL_0x0.bin`) égetéssel változik.

## Közös tudnivalók

- Csatlakozó: 1,25 mm-es, PicoBlade-kompatibilis (pl. Hestore JT-A1250H-4P-300, -2P-300).
- **120 Ω:** a CAN modulon fix 120 Ω-os ellenállás van. Asztali próbán (csak terminál + joystick) maradhat, traktoron le kell forrasztani.
- Busz sebesség: 250 kbit/s (ISOBUS).
- Táp: asztalon USB-C; traktoron 12 V → 5 V autós step-down tápegység (túlfeszültség-védelemmel). A GND legyen közös a traktor GND-jével.
