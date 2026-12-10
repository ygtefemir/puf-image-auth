//  kare al -> ozet -> nonce -> kart imzalar -> kayitli Q ile dogrula.
//
//  Kullanim:
//    kamera-imza [--dosya kare.png | --kamera 0] [--q cihaz_q.txt]
//                [--juart juart-terminal] [--juart-arg ARG]... [--cikti kare] [--ayrinti]
//  Kamera icin: cargo run --release --features kamera -- --kamera 0

mod dogrula;
mod goruntu;
#[cfg(feature = "kamera")]
mod kamera;
mod kart;

use std::time::{Duration, Instant};

struct Ayar {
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
        dosya: None,
        kamera: 0,
        q_dosya: "cihaz_q.txt".into(),
        juart: "juart-terminal".into(),
        juart_arg: Vec::new(),
        cikti: "kare".into(),
        ayrinti: false,
        bekle: 15,
    };
    let mut it = std::env::args().skip(1);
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

fn calis() -> Result<bool, String> {
    let a = ayar_oku()?;

    // Kayitli Q: kayit sirasinda kartin bastigi deger (hex, 128 karakter).
    let q_hex = std::fs::read_to_string(&a.q_dosya).map_err(|e| format!("{}: {e}", a.q_dosya))?;
    let q = hex::decode(q_hex.trim()).map_err(|_| format!("{}: hex degil", a.q_dosya))?;
    let vk = dogrula::anahtar(&q)?;

    let t0 = Instant::now();
    let kare = kare_al(&a)?;
    let t_kare = t0.elapsed();
    let ozet = goruntu::ozet(&kare);
    println!("kare   {}x{}  ({} ms)", kare.genislik, kare.yukseklik, t_kare.as_millis());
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

    // Kare ve imza kaydi.
    let png = format!("{}.png", a.cikti);
    let txt = format!("{}.imza.txt", a.cikti);
    goruntu::png_yaz(&kare, &png)?;
    std::fs::write(&txt, format!(
        "ozet {}\nnonce {}\nimza {}\nq {}\n",
        hex::encode(ozet), hex::encode(nonce), hex::encode(imza), hex::encode(&q)))
        .map_err(|e| format!("{txt}: {e}"))?;
    println!("kaydedildi: {png}, {txt}");

    Ok(gecerli && red)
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
