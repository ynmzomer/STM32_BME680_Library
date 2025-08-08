# STM32F446 BME680 Uygulama Kodu (I2C)

Bu repo, **STM32F446** için BME680 sensörünü **I2C** üzerinden çalıştıran bir uygulama örneği içerir. Kod, STM32 HAL sürücülerini kullanır ve CubeMX ile kolayca yapılandırılabilir.

> Not: Bu proje bir **uygulama örneği**dir; temel BME680 sürücüsü harici bir kütüphaneden alınmıştır (aşağıdaki *Kaynakça* bölümüne bkz).

---

## Özellikler
- STM32F446 (F4 serisi) ile uyumlu
- I2C (7-bit adres: `0x76` veya `0x77`)
- Tek ölçüm veya periyodik ölçüm
- Sıcaklık, nem, basınç, gaz direnci okuma

---

## Donanım Bağlantıları

| BME680 Pin | STM32F446 (I2C1 ör.) |
|------------|-----------------------|
| VCC        | 3V3                   |
| GND        | GND                   |
| SCL        | PB8 (I2C1_SCL)       |
| SDA        | PB9 (I2C1_SDA)       |

> İstersen I2C2/I2C3 de kullanılabilir; pinleri CubeMX’te güncelle.

---

## Proje Kurulumu (CubeMX / HAL)

1. **Clock**: HSI/HSE ayarlarını proje gereğine göre yap.
2. **I2C**: Örn. I2C1’i **Fast Mode (400kHz)** veya **Standard (100kHz)** seç.
3. **GPIO**: SCL/SDA için **Open Drain + Pull-up** (harici 4.7k pull-up önerilir).
4. **NVIC**: Gerekirse I2C interruptlarını aç.
5. **Project Manager → Advanced Settings**: HAL’ı etkin bırak.
6. Kod üret (`Generate Code`) ve bu repo’nun `src/`, `include/` yapısı ile entegre et.

---

## Dizın Yapısı (öneri)

https://github.com/adafruit/Adafruit_BME680/tree/master

