//! Saglam filigranin saldiri testi: `kamera-imza saldiri kare.png [--delta D]`.
//! Kareye ornek bir kimlik gomer, bilinen bozulmalari uygular ve her birinde okunan kimligin
//! Hamming uzakligini basar

use crate::goruntu::Kare;
use crate::saglam::{self, ESIK, KIMLIK_BIT};
use image::{imageops, ImageBuffer, RgbImage};
use std::io::Cursor;

fn resim(k: &Kare) -> RgbImage {
    ImageBuffer::from_raw(k.genislik, k.yukseklik, k.rgb.clone()).expect("boyut")
}

fn kare(r: RgbImage) -> Kare {
    Kare { genislik: r.width(), yukseklik: r.height(), rgb: r.into_raw() }
}

fn jpeg(k: &Kare, kalite: u8) -> Result<(Kare, usize), String> {
    let mut tampon = Vec::new();
    let mut enc = image::codecs::jpeg::JpegEncoder::new_with_quality(Cursor::new(&mut tampon), kalite);
    enc.encode(&k.rgb, k.genislik, k.yukseklik, image::ExtendedColorType::Rgb8)
        .map_err(|e| e.to_string())?;
    let n = tampon.len();
    let r = image::load_from_memory(&tampon).map_err(|e| e.to_string())?.to_rgb8();
    Ok((kare(r), n))
}

fn boyutla(k: &Kare, oran: f32) -> Kare {
    let w = (k.genislik as f32 * oran).round() as u32;
    let h = (k.yukseklik as f32 * oran).round() as u32;
    kare(imageops::resize(&resim(k), w, h, imageops::FilterType::Triangle))
}

fn piksel<F: Fn(u8, usize) -> u8>(k: &Kare, f: F) -> Kare {
    Kare {
        genislik: k.genislik,
        yukseklik: k.yukseklik,
        rgb: k.rgb.iter().enumerate().map(|(i, &p)| f(p, i)).collect(),
    }
}

pub fn calistir(png: &str, delta: f32) -> Result<bool, String> {
    let mut k = crate::goruntu::png_oku(png)?;
    let id: [u8; 8] = *b"\xe5\xa4\xda\x60\x5a\x17\x93\x2c";
    let temiz = saglam::oku_delta(&k, delta)?;
    let psnr = saglam::gom_delta(&mut k, &id, delta)?;
    println!("{png}: {}x{}, DELTA {delta}, PSNR {psnr:.1} dB, esik {ESIK}/{KIMLIK_BIT}",
             k.genislik, k.yukseklik);
    println!("{:<34} {:>8}  {}", "saldiri", "hamming", "sonuc");
    let h0 = saglam::hamming(&temiz.kimlik, &id);
    println!("{:<34} {h0:>8}  {}", "filigransiz orijinal",
             if h0 <= ESIK { "KIMLIK BULUNDU  (beklenmedik)" } else { "bulunamadi" });
    let mut hepsi = h0 > ESIK;
    let mut satir = |ad: &str, s: Result<Kare, String>, beklenen: Option<bool>| {
        let (h, not) = match s.and_then(|s| saglam::oku_delta(&s, delta).map(|o| saglam::hamming(&o.kimlik, &id))) {
            Ok(h) => (h.to_string(), if h <= ESIK { "KIMLIK BULUNDU" } else { "bulunamadi" }),
            Err(e) => ("-".into(), if e.contains("kucuk") { "okunamadi (cok kucuk)" } else { "hata" }),
        };
        let bulundu = not == "KIMLIK BULUNDU";
        let uyumsuz = beklenen.is_some_and(|b| b != bulundu);
        if uyumsuz {
            hepsi = false;
        }
        println!("{ad:<34} {h:>8}  {not}{}", if uyumsuz { "  (beklenmedik)" } else { "" });
    };

    satir("saldiri yok", Ok(piksel(&k, |p, _| p)), Some(true));
    for q in [90u8, 75, 50, 30, 15, 10] {
        let (s, n) = jpeg(&k, q)?;
        satir(&format!("JPEG kalite {q} ({} KB)", n / 1024), Ok(s), None);
    }
    for o in [0.75f32, 0.5, 0.35] {
        satir(&format!("kucultme x{o}"), Ok(boyutla(&k, o)), None);
    }
    satir("kucult x0,5 + geri buyut", Ok(boyutla(&boyutla(&k, 0.5), 2.0)), None);
    satir("kucult x0,5 + JPEG 75", jpeg(&boyutla(&k, 0.5), 75).map(|x| x.0), None);
    satir("bulaniklastirma (sigma 1)", Ok(kare(imageops::blur(&resim(&k), 1.0))), None);
    satir("parlaklik +30", Ok(piksel(&k, |p, _| p.saturating_add(30))), None);
    let mut s = 12345u32;
    let gurultu: Vec<i32> = (0..k.rgb.len()).map(|_| {
        s ^= s << 13; s ^= s >> 17; s ^= s << 5; (s % 21) as i32 - 10 }).collect();
    satir("gurultu (+-10)", Ok(piksel(&k, |p, i| (p as i32 + gurultu[i]).clamp(0, 255) as u8)), None);
    for c in [1.2f32, 1.5] {
        satir(&format!("kontrast x{c}"), Ok(piksel(&k, |p, _| ((p as f32 - 128.0) * c + 128.0).clamp(0.0, 255.0) as u8)), None);
    }
    let r = resim(&k);
    let (w, h) = (k.genislik, k.yukseklik);
    satir("kirpma %10 (esitleme yok)",
          Ok(kare(imageops::crop_imm(&r, w / 20, h / 20, w * 9 / 10, h * 9 / 10).to_image())), None);
    Ok(hepsi)
}
