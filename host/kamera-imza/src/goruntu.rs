//  Kare ve kare ozeti.
// 
//  Ozet ham piksel uzerinden alinir, boylece ayni
//  goruntu farkli sikistirmayla kaydedilse de ozet degismez.
//  Filigranin gomuldugu ilk GOMME_BAYT baytin en dusuk biti (LSB) ozete girmez, imza bu
//  bitlere gomulur; gomme sonrasi ozet ayni kalmali ki imza dogrulanabilsin.
//  Geri kalan her bit (diger baytlarin LSB'leri dahil) ozete girer.
 
use crate::filigran::GOMME_BAYT;
use sha2::{Digest, Sha256};
 
/// RGB kare: satir satir, piksel basina 3 bayt (R, G, B).
pub struct Kare {
    pub genislik: u32,
    pub yukseklik: u32,
    pub rgb: Vec<u8>,
}
 
const ETIKET: &[u8] = b"PUF-IMG-v1";
 
/// ozet = SHA-256("PUF-IMG-v1"  genislik / yukseklik / ilk GOMME_BAYT bayt & 0xFE / gerisi oldugu gibi)
pub fn ozet(k: &Kare) -> [u8; 32] {
    let mut h = Sha256::new();
    h.update(ETIKET);
    h.update(k.genislik.to_be_bytes());
    h.update(k.yukseklik.to_be_bytes());
    // yalniz filigran bolgesinin LSB'sini sifirla, gerisi oldugu gibi.
    let n = GOMME_BAYT.min(k.rgb.len());
    let mut maskeli = [0u8; GOMME_BAYT];
    for (m, &b) in maskeli.iter_mut().zip(&k.rgb[..n]) {
        *m = b & 0xFE;
    }
    h.update(&maskeli[..n]);
    h.update(&k.rgb[n..]);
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
 