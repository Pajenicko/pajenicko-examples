# ESP32-S3-CAM s kamerou GC2145

Vývojová deska s ESP32-S3 (WiFi + BLE), kamerou **GC2145** (2 Mpx), 16 MB flash, 8 MB PSRAM (OPI), slotem na microSD a RGB LED WS2812B.
Rozměrově kopie AiThinker ESP32-CAM, ale **pinout je jiný**.

Produkt: https://pajenicko.cz/esp32-s3-cam-vyvojova-deska-s-kamerou-gc2145

> Vše níže bylo ověřeno na skutečné desce (ESP32-S3 QFN56 rev v0.2, MAC začíná `3c:0f:02`), kromě položek označených „neověřeno“.

## Pinout

Pinout pochází z [dokumentace Prusa-Firmware-ESP32-Cam](https://github.com/prusa3d/Prusa-Firmware-ESP32-Cam/tree/master/doc/ESP32-S3-CAM) (obrázek `pinout.png`) a z jejich `module_ESP32-S3-CAM.h`. Piny kamery jsme potvrdili: senzor odpověděl na SCCB a vrátil `PID=0x2145`.

Hlavička (pohled shora, kamera nahoře):

| Levá řada | | Pravá řada | |
|---|---|---|---|
| 5V | | 3V3 | |
| GND | | GND | |
| GPIO14 | reset konfigurace (Prusa FW) | GPIO0 | BOOT |
| GPIO47 | výstup pro externí FLASH LED | GPIO20 | (USB D+) |
| GPIO38 | SD CMD | GPIO19 | (USB D-) |
| GPIO39 | SD CLK | RX | UART0 RX |
| GPIO40 | SD D0 | TX | UART0 TX |
| GPIO41 | volný | EN | reset |

Pořadí pinů vychází z ručně kresleného obrázku Prusy, před zapojením ho zkontrolujte podle potisku desky. Prusa na GPIO20 zapojuje DHT22, ale na této desce je GPIO19/20 zároveň nativní USB, takže tam senzor raději nepřipojujte.

Interní zapojení (není vyvedeno na hlavičku):

| Funkce | GPIO |
|---|---|
| Kamera XCLK | 15 |
| Kamera SIOD / SIOC (SCCB) | 4 / 5 |
| Kamera VSYNC / HREF / PCLK | 6 / 7 / 13 |
| Kamera Y2…Y9 (D0…D7) | 11, 9, 8, 10, 12, 18, 17, 16 |
| RGB LED WS2812B | 48 |
| microSD (1-bit SDMMC) | CLK 39, CMD 38, D0 40 (neověřeno, SD karta nebyla vložena) |
| PWDN / RESET kamery | nezapojeno (-1) |

Externí FLASH LED na GPIO47 spínejte **tranzistorem**, GPIO snese max. ~40 mA.

## Zjištění, na která narazíte

- **GC2145 nemá v ovladači `esp32-camera` hardwarové JPEG.** S `PIXFORMAT_JPEG` skončí init chybou `0x106` („JPEG format is not supported on this sensor“). Používejte `PIXFORMAT_RGB565` a JPEG vytvořte softwarově přes `frame2jpg()`.
- Deska používá **nativní USB** (USB-Serial/JTAG), v Arduinu proto nastavte `USB CDC On Boot: Enabled`. Port se jmenuje `/dev/cu.usbmodemXXXX`, ne `usbserial`.
- Při otevření portu některými terminály se deska restartuje do **download módu** (v logu `waiting for download`). V takovém případě ji vyresetujte tlačítkem RST nebo ji nahrajte znovu.
- Výchozí firmware z výroby byl jen diagnostický skeč („ESP32-S3 CAMERA DIAGNOSTIKA“), ne webový firmware z popisu produktu.

## Example: `cam_example/`

MJPEG stream + snímek přes WiFi + ovládání RGB LED.

Nastavení Arduino IDE / `arduino-cli` (jádro `esp32:esp32` 3.x):

```
arduino-cli compile --fqbn "esp32:esp32:esp32s3:CDCOnBoot=cdc,PSRAM=opi,FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,FlashMode=qio" cam_example
arduino-cli upload  --fqbn "esp32:esp32:esp32s3:CDCOnBoot=cdc,PSRAM=opi,FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,FlashMode=qio" -p /dev/cu.usbmodemXXXX cam_example
```

V Arduino IDE: Board *ESP32S3 Dev Module*, *USB CDC On Boot* Enabled, *PSRAM* OPI PSRAM, *Flash Size* 16MB.

Použití:

1. Bez nastavení WiFi deska vytvoří AP **`ESP32-S3-CAM`** (heslo `12345678`), pak otevřete `http://192.168.4.1/`.
2. Pro připojení do vaší sítě zadejte v sériovém terminálu (115200) `wifi NAZEV_SITE HESLO`. Údaje se uloží do flash a deska se restartuje. IP adresu vypíše do terminálu.
3. Adresy: `/` stránka se streamem, `/stream` MJPEG, `/jpg` jeden snímek, `/led?c=ff00ff` barva RGB LED.

Barva RGB LED při startu: modrá = start, zelená = připojeno k WiFi, oranžová = AP mód, červená = chyba kamery.
