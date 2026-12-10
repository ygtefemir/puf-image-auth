//  Kare ve kare ozeti.
// 
//  Ozet ham piksel uzerinden alinir, boylece ayni
//  goruntu farkli sikistirmayla kaydedilse de ozet degismez.
//  Her baytin en dusuk biti (LSB) ozete girmez, filigran adiminda imza bu bitlere
//  gomulecek; gomme sonrasi ozet ayni kalmali ki imza dogrulanabilsin.

use sha2::{Digest, Sha256};

/// RGB kare: satir satir, piksel basina 3 bayt (R, G, B).
pub struct Kare {
    pub genislik: u32,
    pub yukseklik: u32,
    pub rgb: Vec<u8>,
}

const ETIKET: &[u8] = b"PUF-IMG-v1";

/// ozet = SHA-256("PUF-IMG-v1"  genislik / yukseklik / her bayt & 0xFE)
pub fn ozet(k: &Kare) -> [u8; 32] {
    let mut h = Sha256::new();
    h.update(ETIKET);
    h.update(k.genislik.to_be_bytes());
    h.update(k.yukseklik.to_be_bytes());
    // tüm kareyi kopyalamadan LSB'yi sifirla.
    let mut tampon = [0u8; 4096];
    for parca in k.rgb.chunks(tampon.len()) {
        for (t, &b) in tampon.iter_mut().zip(parca) {
            *t = b & 0xFE;
        }
        h.update(&tampon[..parca.len()]);
    }
    h.finalize().into()
}

pub fn png_oku(yol: &str) -> Result<Kare, String> {
    let img = image::open(yol).map_err(|e| format!("{yol}: {e}"))?.to_rgb8();
    Ok(Kare { genislik: img.width(), yukseklik: img.height(), rgb: img.into_raw() })
}

pub fn png_yaz(k: &Kare, yol: &str) -> Result<(), String> {
    image::save_buffer(yol, &k.rgb, k.genislik, k.yukseklik, image::ColorType::Rgb8)
        .map_err(|e| format!("{yol}: {e}"))
}
