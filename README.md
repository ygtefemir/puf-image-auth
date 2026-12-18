<div align="center">

# puf-image-auth

**Kopyalanamayan kamera kimliği: anahtarı hiçbir yerde saklamayan, çipin kendisinden üreten FPGA tabanlı görüntü imzalama**

*Unclonable camera identity: an FPGA RO-PUF regenerates the signing key on every request, signs each frame with ECDSA P-256 and embeds the proof in the image.*

![FPGA](https://img.shields.io/badge/FPGA-Cyclone%20IV%20E%20(DE2--115)-0071C5)
![CPU](https://img.shields.io/badge/CPU-Nios%20V%2Fg%20%40%2050%20MHz-555)
![Crypto](https://img.shields.io/badge/imza-ECDSA%20P--256-2E7D32)
![ECC](https://img.shields.io/badge/hata%20d%C3%BCzeltme-BCH(255%2C215%2C5)-6A1B9A)
![Status](https://img.shields.io/badge/durum-akademik%20prototip-orange)

[Nasıl çalışır](#nasıl-çalışır) •
[Sonuçlar](#sonuçlar) •
[Hızlı başlangıç](#hızlı-başlangıç) •
[Repo yapısı](#repo-yapısı) •
[Sınırlamalar](#sınırlamalar-ve-yol-haritası)

</div>

---

## Neden?

Bir güvenlik kamerasının görüntüsü mahkemede, sigortada ya da haberde kanıt olarak kullanılacaksa iki şey kanıtlanmalı: **hangi cihazdan geldiği** ve **sonradan değiştirilmediği**. Cihaz kimliği genelde kalıcı bellekte saklanan bir anahtarla kanıtlanır; anahtar okunursa başka bir cihaz o kamera gibi davranabilir.

Bu projede anahtar **hiçbir bellekte durmaz**. Her imza isteğinde FPGA'daki 1.024 halka osilatörün üretimden gelen frekans farklarından yeniden üretilir, imza atılır ve silinir.

## Özellikler

- **RO-PUF ile anahtar üretimi:** 1.024 RO, 1-out-of-4 maskeleme, BCH(255,215,5) kodlu fuzzy extractor, kalan entropi ≈214 bit
- **Anahtar çipten çıkmaz:** d = SHA-256(w), her `SIGN` isteğinde türetilir ve silinir; doğrulayıcı yalnız açık anahtarı (Q) bilir
- **Tekrar koruması:** doğrulayıcının ürettiği 16 baytlık nonce imzaya bağlanır, eski imza yeni istekte geçersizdir
- **İkili filigran:**
  - kırılgan (LSB): `"PUF1" ‖ nonce ‖ imza`, tek bitlik değişikliği yakalar
  - sağlam (DCT/QIM): cihaz kimliği, JPEG kalite 10'a ve ×0,35 küçültmeye dayanır
- **Kendini doğrulayan dosya:** PNG yalnız kayıtlı Q ile, başka hiçbir veri olmadan doğrulanır

## Nasıl çalışır

```mermaid
flowchart LR
    subgraph PC["Bilgisayar modülü"]
        CAM[Kamera<br/>1280×720] --> RW[Sağlam filigran<br/>DCT/QIM]
        RW --> H[Özet SHA-256<br/>+ nonce 16 B]
        V[Doğrulama<br/>kayıtlı Q ile] --> FW[Kırılgan filigran<br/>LSB → PNG]
    end
    subgraph FPGA["FPGA kartı (DE2-115)"]
        RO[1.024 RO] --> M[1-of-4 maskeleme<br/>256 bit]
        M --> FE[Fuzzy extractor<br/>BCH 255,215,5]
        FE --> D[d = SHA-256 w]
        D --> S[ECDSA P-256<br/>Nios V/g]
    end
    H -- "SIGN özet‖nonce" --> S
    S -- "SIGNED r‖s" --> V
```

Kart ile bilgisayar JTAG UART üzerinden satır tabanlı hex metinle konuşur:

```mermaid
sequenceDiagram
    participant PC as Bilgisayar modülü
    participant K as FPGA kartı
    PC->>PC: kare al, sağlam filigran, özet, nonce
    PC->>K: SIGN özet (32 B) ‖ nonce (16 B)
    K->>K: PUF ölç → maskele → BCH → d → imza → d'yi sil
    K->>PC: SIGNED r ‖ s
    PC->>PC: kayıtlı Q ile doğrula, kırılgan filigranı göm, PNG kaydet
```

Yardımcı veri (çift seçimi 256 B + code-offset 32 B) kayıtta bir kez üretilir ve açıktır; anahtar hakkında en fazla 40 bit sızdırır.

## Sonuçlar

Tüm ölçümler oda sıcaklığında, DE2-115 üzerinde.

| | |
| --- | --- |
| 1.024 RO ortalama frekans / değişim katsayısı | 285 MHz / %8,7 |
| 1-out-of-4 en küçük çift farkı | 566 sayım (gürültü %99 değeri 46) |
| 5 turda değişen bit | 0 / 1.280 |
| Kalan entropi | ≈214 bit |
| PUF bloğu / tüm sistem | 8.310 LE / 17.127 LE (%15) |
| Kartta d türetme + imza | 1.106 ms |
| Uçtan uca istek (bağlantı dahil) | 2.054–2.169 ms |
| Sağlam filigran PSNR | 39,4 dB |

**Yerleşimin etkisi.** RO çiftleri aynı LAB'e sabitlenince yönlendirmeden gelen fark kalktı, değişim katsayısı %20,2'den %9,1'e düştü:

<p align="center"><img src="docs/img/yerlesim_cv.png" width="720" alt="64 RO'nun sıralı frekansları: kısıtsız yerleşimde CV %20,2, merkez yerleşimde %9,1"></p>

**Kurcalama.** Filigranlı kare geçerli; filtre uygulanınca filigran silinir, küçük bir X eklenince özet değişir:

<p align="center"><img src="docs/img/kurcalama.png" width="900" alt="Üç kare: filigranlı geçerli, filtreli geçersiz, X eklenmiş geçersiz"></p>

## Hızlı başlangıç

### Gereksinimler

- Terasic DE2-115, Quartus Prime Lite 25.1, Nios V araç zinciri (RiscFree), `juart-terminal`
- Bilgisayar tarafı için Rust (cargo)

### Kart

```bash
# 1. Hazır programı yükle (ya da hw/d2_top.qpf'yi derle; önce soc.qsys için Generate HDL)
quartus_pgm -m jtag -o "p;releases/puf-v1/soc_test.sof"

# 2. BSP ve yazılım
niosv-bsp -g fw/bsp/settings.bsp
cmake -S fw/app -B fw/app/build && cmake --build fw/app/build
niosv-download -g fw/app/build/app.elf
```

`fw/app/puf_demo.c` içinde `PUF_ENROLL 1` kayıt yapar ve yardımcı veriyi basar (`fw/app/helper_data.h` olarak kaydedilir); `0` ile kart açılışta aynı Q'yu üretip `READY` der.

### Bilgisayar

```bash
cd host/kamera-imza
cargo run --release --features kamera -- --kamera 0   # kare al, imzalat, filigranla, PNG kaydet
cargo run --release -- --dosya kare.png               # kamerasız, dosyadan
cargo run --release -- dogrula kare.png               # dosyayı tek başına doğrula
cargo run --release -- saldiri kare.png               # sağlam filigran dayanıklılık denemeleri
```

## Repo yapısı

```
puf-image-auth/
├── hw/
│   ├── rtl/            RO, sayaç, decoder, mux, ölçüm FSM'i, ro_puf
│   ├── tb/             modül testbench'leri (Questa)
│   ├── soc.qsys        Nios V/g + 64 KB çip içi bellek + PIO + JTAG UART
│   └── soc_test.qsf    1.024 RO'nun Location atamaları dahil
├── fw/
│   ├── app/            puf_demo.c (ana program), maskeleme, BCH, fuzzy extractor,
│   │                   anahtar türetme, RNG, SIGN/SIGNED protokolü
│   │                   ro_measure.c / main.c: ham ölçüm ve P-256 süre denemeleri
│   ├── bsp/            settings.bsp
│   └── lib/p256-m/     ECDSA/ECDH P-256 (Apache 2.0)
├── host/
│   ├── kamera-imza/    kamera, özet, nonce, kart haberleşmesi, filigranlar, doğrulama
│   └── verify/         ilk bağımsız imza doğrulama denemesi
├── releases/puf-v1/    kayıtlı yardımcı veriyle eşleşen .sof
└── docs/data/          1.024 RO ham ölçümü (6 tur)
```

## Sınırlamalar ve yol haritası

Bu bir akademik prototip; aşağıdakiler bilinçli olarak açık bırakıldı.

- [ ] Sıcaklık ve voltaj altında ölçüm (kart muhafazalı)
- [ ] Çipler arası benzersizlik (ikinci kart yok)
- [ ] Rastgele sayı kaynağının SP 800-90B'ye göre doğrulanması
- [ ] Kameranın FPGA'ya doğrudan bağlanması (şu an özet bilgisayarda alınıyor, bilgisayar güvenilir varsayılıyor)
- [ ] JTAG yerine UART/USB, üründe hata ayıklama erişiminin kapatılması
- [ ] Yardımcı verinin EEPROM/flash'ta saklanması
- [ ] ECDH ile şifreli kanal (şu an gizlilik yok: kapsam kaynak, bütünlük ve tazelik)
- [ ] Sağlam filigrana kırpma/döndürme için eşitleme adımı
- [ ] Çoklu kamera, düğümler arası güven ve fiziksel müdahale tespiti (Bitirme çalışması)

## Kaynaklar

- G. E. Suh, S. Devadas, *Physical Unclonable Functions for Device Authentication and Secret Key Generation*, DAC 2007
- B. Chen, G. W. Wornell, *Quantization Index Modulation*, IEEE Trans. Information Theory, 2001
- [p256-m](https://github.com/mpg/p256-m), M. Pégourié-Gonnard
