//  kare al -> saglam filigran (cihaz kimligi) -> ozet -> nonce -> kart imzalar
//  -> kayitli Q ile dogrula -> nonce+imzayi LSB filigrani olarak gom -> PNG kaydet.
//  dogrula modu: yalniz dosyadan; kirilgan (imza) ve saglam (kimlik) filigrani ayri ayri kontrol eder.
//  saldiri modu: saglam filigrani JPEG, yeniden boyutlama vb. bozulmalarla dener.
//
//  Kullanim:
//    kamera-imza [--dosya kare.png | --kamera 0] [--q cihaz_q.txt]
//                [--juart juart-terminal] [--juart-arg ARG]... [--cikti kare] [--ayrinti]
//    kamera-imza dogrula kare.png [--q cihaz_q.txt]
//    kamera-imza saldiri kare.png [--delta 6]
//  Kamera icin: cargo run --release --features kamera -- --kamera 0

mod dogrula;
mod filigran;
mod goruntu;
#[cfg(feature = "kamera")]
mod kamera;
mod kart;
mod saglam;
mod saldiri;

use std::time::{Duration, Instant};

struct Ayar {
    dogrula: Option<String>,
    saldiri: Option<String>,
    delta: f32,
    dosya: Option<String>,
    kamera: u32,
    q_dosya: String,
    juart: String,
    juart_arg: Vec<String>,
    cikti: String,
    ayrinti: bool,
    bekle: u64,
}

fn ayar_oku() -> Result<Ayar, String> {
    let mut a = Ayar {
        dogrula: None,
        saldiri: None,
        delta: saglam::DELTA,
        dosya: None,
        kamera: 0,
        q_dosya: "cihaz_q.txt".into(),
        juart: "juart-terminal".into(),
        juart_arg: Vec::new(),
        cikti: "kare".into(),
        ayrinti: false,
        bekle: 15,
    };
    let mut it = std::env::args().skip(1).peekable();
    if it.peek().map(String::as_str) == Some("dogrula") {
        it.next();
        a.dogrula = Some(it.next().ok_or("dogrula bir PNG yolu ister")?);
    } else if it.peek().map(String::as_str) == Some("saldiri") {
        it.next();
        a.saldiri = Some(it.next().ok_or("saldiri bir PNG yolu ister")?);
    }
    while let Some(x) = it.next() {
        let mut deger = || it.next().ok_or(format!("{x} bir deger ister"));
        match x.as_str() {
            "--dosya" => a.dosya = Some(deger()?),
            "--kamera" => a.kamera = deger()?.parse().map_err(|_| "--kamera sayi ister")?,
            "--q" => a.q_dosya = deger()?,
            "--juart" => a.juart = deger()?,
            "--juart-arg" => a.juart_arg.push(deger()?),
            "--cikti" => a.cikti = deger()?,
            "--bekle" => a.bekle = deger()?.parse().map_err(|_| "--bekle sayi ister")?,
            "--ayrinti" => a.ayrinti = true,
            "--delta" => a.delta = deger()?.parse().map_err(|_| "--delta sayi ister")?,
            _ => return Err(format!("bilinmeyen secenek: {x}")),
        }
    }
    Ok(a)
}

fn kare_al(a: &Ayar) -> Result<goruntu::Kare, String> {
    if let Some(yol) = &a.dosya {
        return goruntu::png_oku(yol);
    }
    #[cfg(feature = "kamera")]
    {
        return kamera::kare_al(a.kamera, 10);
    }
    #[cfg(not(feature = "kamera"))]
    Err("kamera destegi yok: --features kamera ile derle ya da --dosya ver".into())
}

fn q_oku(yol: &str) -> Result<(Vec<u8>, p256::ecdsa::VerifyingKey), String> {
    // Kayitli Q: kayit sirasinda kartin bastigi deger (hex, 128 karakter).
    let q_hex = std::fs::read_to_string(yol).map_err(|e| format!("{yol}: {e}"))?;
    let q = hex::decode(q_hex.trim()).map_err(|_| format!("{yol}: hex degil"))?;
    let vk = dogrula::anahtar(&q)?;
    Ok((q, vk))
}

// Yalniz dosyadan: filigrani oku, ozeti yeniden hesapla, Q ile dogrula.
fn dosyayi_dogrula(png: &str, vk: &p256::ecdsa::VerifyingKey) -> Result<bool, String> {
    let kare = goruntu::png_oku(png)?;
    let yuk = filigran::oku(&kare.rgb)?;
    let ozet = goruntu::ozet(&kare);
    Ok(dogrula::dogrula(vk, &ozet, &yuk.nonce, &yuk.imza))
}

/// Saglam filigran: kareden kimligi oku, kayitli Q'nun kimligiyle karsilastir.
fn kimlik_kontrol(kare: &goruntu::Kare, q: &[u8]) -> Result<(bool, u32), String> {
    let okunan = saglam::oku(kare)?;
    let h = saglam::hamming(&okunan.kimlik, &saglam::kimlik(q));
    Ok((h <= saglam::ESIK, h))
}

fn dogrula_modu(a: &Ayar, png: &str) -> Result<bool, String> {
    let (q, vk) = q_oku(&a.q_dosya)?;
    // Saglam filigran: sikistirilmis/boyutlanmis kopyada da cihaz kimligi aranir.
    let kare = goruntu::png_oku(png)?;
    match kimlik_kontrol(&kare, &q) {
        Ok((true, h)) => println!("{png}: saglam filigran: cihaz kimligi BULUNDU (fark {h}/{} bit)",
                                  saglam::KIMLIK_BIT),
        Ok((false, h)) => println!("{png}: saglam filigran: cihaz kimligi yok (fark {h}/{} bit)",
                                   saglam::KIMLIK_BIT),
        Err(e) => println!("{png}: saglam filigran okunamadi ({e})"),
    }
    // Filigranin okunamamasi da bir dogrulama sonucudur (kare bozulmus), program hatasi degil.
    let gecerli = match dosyayi_dogrula(png, &vk) {
        Ok(g) => g,
        Err(e) if e.starts_with("filigran") => {
            println!("{png}: kirilgan filigran: GECERSIZ ({e})");
            return Ok(false);
        }
        Err(e) => return Err(e),
    };
    println!("{png}: kirilgan filigran: {}", if gecerli { "GECERLI (bu cihaz imzalamis, kare degismemis)" }
                          else { "GECERSIZ (kare degismis ya da baska cihaz)" });
    Ok(gecerli)
}

fn calis() -> Result<bool, String> {
    let a = ayar_oku()?;
    if let Some(png) = &a.dogrula {
        return dogrula_modu(&a, png);
    }
    if let Some(png) = &a.saldiri {
        return saldiri::calistir(png, a.delta);
    }
    let (q, vk) = q_oku(&a.q_dosya)?;

    let t0 = Instant::now();
    let mut kare = kare_al(&a)?;
    let t_kare = t0.elapsed();
    if kare.rgb.len() < filigran::GOMME_BAYT {
        return Err("kare filigran icin cok kucuk".into());
    }
    println!("kare   {}x{}  ({} ms)", kare.genislik, kare.yukseklik, t_kare.as_millis());

    // Saglam filigran ozetten ONCE: ozet (ve imza) filigranli kareyi kapsar.
    let ts = Instant::now();
    let psnr = saglam::gom(&mut kare, &saglam::kimlik(&q))?;
    println!("saglam filigran: kimlik {}  (PSNR {psnr:.1} dB, {} ms)",
             hex::encode(saglam::kimlik(&q)), ts.elapsed().as_millis());
    let ozet = goruntu::ozet(&kare);
    println!("ozet   {}", hex::encode(ozet));

    // Nonce: isletim sisteminin kriptografik rastgele kaynagi. Her istekte yeni.
    let mut nonce = [0u8; 16];
    getrandom::getrandom(&mut nonce).map_err(|e| format!("nonce uretilemedi: {e}"))?;
    println!("nonce  {}", hex::encode(nonce));

    let mut kart = kart::Kart::ac(&a.juart, &a.juart_arg)?;
    kart.ayrinti = a.ayrinti;
    let t1 = Instant::now();
    let imza = kart.imzala(&ozet, &nonce, Duration::from_secs(a.bekle))?;
    let t_imza = t1.elapsed();
    drop(kart);
    println!("imza   {}  ({} ms, kanal dahil)", hex::encode(imza), t_imza.as_millis());

    let gecerli = dogrula::dogrula(&vk, &ozet, &nonce, &imza);
    println!("dogrulama (kayitli Q): {}", if gecerli { "GECERLI" } else { "GECERSIZ" });

    // Tekrar oynatma kontrolu: ayni imza baska bir nonce ile kabul edilmemeli.
    let mut baska = nonce;
    baska[0] ^= 1;
    let red = !dogrula::dogrula(&vk, &ozet, &baska, &imza);
    println!("ayni imza, baska nonce: {}", if red { "RED (beklenen)" } else { "KABUL (HATA!)" });

    // Filigran: nonce + imza karenin LSB'lerine; PNG (kayipsiz) olarak kaydet.
    let t2 = Instant::now();
    filigran::gom(&mut kare.rgb, &filigran::Yuk { nonce, imza })?;
    let png = format!("{}.png", a.cikti);
    goruntu::png_yaz(&kare, &png)?;
    let t_gom = t2.elapsed();

    // Kare ve imza kaydi.
    let txt = format!("{}.imza.txt", a.cikti);
    std::fs::write(&txt, format!(
        "ozet {}\nnonce {}\nimza {}\nq {}\n",
        hex::encode(ozet), hex::encode(nonce), hex::encode(imza), hex::encode(&q)))
        .map_err(|e| format!("{txt}: {e}"))?;
    println!("filigranli kare: {png} (gomme+kayit {} ms), kayit: {txt}", t_gom.as_millis());

    // Oz-kontrol: kaydedilen dosyayi diskten yeniden okuyup yalniz filigranla dogrula.
    let dosya_ok = dosyayi_dogrula(&png, &vk)?;
    println!("dosyadan dogrulama: {}", if dosya_ok { "GECERLI" } else { "GECERSIZ (HATA!)" });
    let (kimlik_ok, h) = kimlik_kontrol(&goruntu::png_oku(&png)?, &q)?;
    println!("dosyadan saglam filigran: {} (fark {h} bit)", if kimlik_ok { "BULUNDU" } else { "YOK (HATA!)" });

    Ok(gecerli && red && dosya_ok && kimlik_ok)
}

fn main() {
    match calis() {
        Ok(true) => {}
        Ok(false) => std::process::exit(1),
        Err(e) => {
            eprintln!("HATA: {e}");
            std::process::exit(2);
        }
    }
}
