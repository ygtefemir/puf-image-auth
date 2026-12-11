//  Saglam filigran: cihaz kimligini (SHA-256(Q)'nun ilk 64 biti) goruntuye gomer.
//  JPEG ve kucultmeden sag cikar. Kanit degil, iz: kanit kirilgan filigrandaki imzadir.
//
//  Nasil: goruntu bloklara bolunur, her blogun 5 DCT katsayisina bir bit QIM ile yazilir.
//  Her bit ~180 yere tekrar yazilir, okurken cogunluk oyu alinir.
//  Okunan 64 bit beklenen kimlikten en fazla ESIK bit farkliysa kimlik bulundu.
//  Kaynak: Chen & Wornell 2001 (QIM).

use crate::goruntu::Kare;
use sha2::{Digest, Sha256};

pub const KIMLIK_BIT: usize = 64;
// Yatay blok sayisi. 1280 genislikte blok 20 piksel.
pub const SUTUN: usize = 64;
// QIM adimi. Buyurse saglamlik artar, goruntu kalitesi (PSNR) duser.
pub const DELTA: f32 = 4.0;
// Kimlik karari: en fazla bu kadar bit farki.
pub const ESIK: u32 = 12;
// En kucuk blok kenari (piksel).
const MIN_BLOK: usize = 4;
// Kullanilan DCT katsayilari (dikey, yatay). Orta-alcak frekans: JPEG bunlari silmez.
const KATSAYI: [(usize, usize); 5] = [(0, 2), (2, 0), (1, 1), (1, 2), (2, 1)];

// Kimlik = SHA-256(Q)'nun ilk 8 bayti.
pub fn kimlik(q: &[u8]) -> [u8; 8] {
    let h: [u8; 32] = Sha256::digest(q).into();
    let mut k = [0u8; 8];
    k.copy_from_slice(&h[..8]);
    k
}

pub struct Okuma {
    pub kimlik: [u8; 8],
    // Bit basina ortalama oy; sifirdan uzaksa bit daha guvenilir.
    pub guven: [f32; KIMLIK_BIT],
}

pub fn hamming(a: &[u8; 8], b: &[u8; 8]) -> u32 {
    a.iter().zip(b).map(|(x, y)| (x ^ y).count_ones()).sum()
}

// Izgara: blok sayisi en-boy oranina bagli, boylece kucultulen goruntude ayni bloklar bulunur.

struct Izgara {
    sutun: usize,
    satir: usize,
    w: usize,
    h: usize,
}

impl Izgara {
    fn yeni(w: usize, h: usize) -> Result<Self, String> {
        let satir = ((SUTUN * h + w / 2) / w).max(1);
        let g = Izgara { sutun: SUTUN, satir, w, h };
        if w / SUTUN < MIN_BLOK || h / satir < MIN_BLOK {
            return Err(format!(
                "saglam filigran icin goruntu cok kucuk ({w}x{h}); blok en az {MIN_BLOK} piksel olmali"
            ));
        }
        Ok(g)
    }
    // i. blogun baslangic pikseli.
    fn x0(&self, i: usize) -> usize {
        (i * self.w + self.sutun / 2) / self.sutun
    }
    fn y0(&self, j: usize) -> usize {
        (j * self.h + self.satir / 2) / self.satir
    }
    fn yer_sayisi(&self) -> usize {
        self.sutun * self.satir * KATSAYI.len()
    }
}

// Sabit tohumlu sozde rastgele sayi (gizli degil).
struct Xs(u64);
impl Xs {
    fn sonraki(&mut self) -> u64 {
        self.0 ^= self.0 << 13;
        self.0 ^= self.0 >> 7;
        self.0 ^= self.0 << 17;
        self.0
    }
}

// Her yer icin: hangi bit (karistirilmis, komsu bloklar farkli bit tasir)
// ve titresim (kafesi kaydirir, filigransiz goruntu rastgele bit verir).
fn yer_tablosu(n: usize) -> (Vec<u8>, Vec<f32>) {
    let mut e: Vec<u8> = (0..n).map(|i| (i % KIMLIK_BIT) as u8).collect();
    let mut s = Xs(0x5055_465f_5749_4431); // "PUF_WID1"
    for i in (1..n).rev() {
        let j = (s.sonraki() % (i as u64 + 1)) as usize;
        e.swap(i, j);
    }
    let t = (0..n).map(|_| (s.sonraki() >> 40) as f32 / (1u64 << 24) as f32).collect();
    (e, t)
}

// DCT taban fonksiyonu (n noktali, u. frekans).
fn taban(u: usize, n: usize) -> Vec<f32> {
    let a = if u == 0 { (1.0 / n as f32).sqrt() } else { (2.0 / n as f32).sqrt() };
    (0..n)
        .map(|x| a * (std::f32::consts::PI * (2 * x + 1) as f32 * u as f32 / (2 * n) as f32).cos())
        .collect()
}

fn parlaklik(k: &Kare) -> Vec<f32> {
    k.rgb
        .chunks_exact(3)
        .map(|p| 0.299 * p[0] as f32 + 0.587 * p[1] as f32 + 0.114 * p[2] as f32)
        .collect()
}

// Her blokta 5 katsayiyi hesaplar ve f'ye verir. f katsayiya eklenecek farki doner
// (okurken 0). Donus: piksel basina parlaklik farki.
fn bloklari_isle<F>(k: &Kare, mut f: F) -> Result<Vec<f32>, String>
where
    F: FnMut(usize, f32) -> f32,
{
    let w = k.genislik as usize;
    let h = k.yukseklik as usize;
    let g = Izgara::yeni(w, h)?;
    let y = parlaklik(k);
    let mut fark = vec![0f32; w * h];
    let mut yer = 0;

    for j in 0..g.satir {
        let (ya, yb) = (g.y0(j), g.y0(j + 1));
        let ny = yb - ya;
        for i in 0..g.sutun {
            let (xa, xb) = (g.x0(i), g.x0(i + 1));
            let nx = xb - xa;
            let olcek = ((nx * ny) as f32).sqrt();
            for &(v, u) in KATSAYI.iter() {
                let (by, bx) = (taban(v, ny), taban(u, nx));
                let mut c = 0f32;
                for yy in 0..ny {
                    let satir = &y[(ya + yy) * w + xa..(ya + yy) * w + xb];
                    let mut s = 0f32;
                    for (xx, &p) in satir.iter().enumerate() {
                        s += bx[xx] * p;
                    }
                    c += by[yy] * s;
                }
                let d = f(yer, c / olcek);
                yer += 1;
                if d != 0.0 {
                    // Farki piksellere geri dagit (ters DCT).
                    let d = d * olcek;
                    for yy in 0..ny {
                        for xx in 0..nx {
                            fark[(ya + yy) * w + xa + xx] += d * by[yy] * bx[xx];
                        }
                    }
                }
            }
        }
    }
    Ok(fark)
}

// Kimligi kareye gomer. Donus: PSNR (dB).
pub fn gom(k: &mut Kare, kimlik: &[u8; 8]) -> Result<f64, String> {
    gom_delta(k, kimlik, DELTA)
}

pub fn gom_delta(k: &mut Kare, kimlik: &[u8; 8], delta: f32) -> Result<f64, String> {
    let g = Izgara::yeni(k.genislik as usize, k.yukseklik as usize)?;
    let (esleme, titresim) = yer_tablosu(g.yer_sayisi());
    let fark = bloklari_isle(k, |yer, c| {
        let b = esleme[yer] as usize;
        let bit = (kimlik[b / 8] >> (7 - b % 8)) & 1;
        let ofset = titresim[yer] * delta + if bit == 1 { delta / 2.0 } else { 0.0 };
        let hedef = ((c - ofset) / delta).round() * delta + ofset;
        hedef - c
    })?;

    let mut kare_hata = 0f64;
    for (p, &d) in k.rgb.chunks_exact_mut(3).zip(&fark) {
        for c in p.iter_mut() {
            let yeni = (*c as f32 + d).round().clamp(0.0, 255.0) as u8;
            kare_hata += ((yeni as f64) - (*c as f64)).powi(2);
            *c = yeni;
        }
    }
    let mse = kare_hata / k.rgb.len() as f64;
    Ok(if mse == 0.0 { f64::INFINITY } else { 10.0 * (255.0f64 * 255.0 / mse).log10() })
}

// Kimligi okur. Orijinal goruntu gerekmez.
pub fn oku(k: &Kare) -> Result<Okuma, String> {
    oku_delta(k, DELTA)
}

pub fn oku_delta(k: &Kare, delta: f32) -> Result<Okuma, String> {
    let g = Izgara::yeni(k.genislik as usize, k.yukseklik as usize)?;
    let (esleme, titresim) = yer_tablosu(g.yer_sayisi());
    let mut oy = [0f32; KIMLIK_BIT];
    let mut sayi = [0u32; KIMLIK_BIT];
    bloklari_isle(k, |yer, c| {
        // d0: katsayinin 0-kafesine uzakligi (0..0,5).
        let r = (c / delta - titresim[yer]).rem_euclid(1.0);
        let d0 = r.min(1.0 - r);
        let b = esleme[yer] as usize;
        oy[b] += d0 - 0.25; // pozitif: 1'e yakin
        sayi[b] += 1;
        0.0
    })?;

    let mut o = Okuma { kimlik: [0; 8], guven: [0.0; KIMLIK_BIT] };
    for b in 0..KIMLIK_BIT {
        o.guven[b] = oy[b] / sayi[b].max(1) as f32;
        if oy[b] > 0.0 {
            o.kimlik[b / 8] |= 1 << (7 - b % 8);
        }
    }
    Ok(o)
}

#[cfg(test)]
mod test {
    use super::*;

    // Test icin yapay kare: gecis + doku + gurultu.
    fn ornek_kare(w: u32, h: u32, tohum: u32) -> Kare {
        let mut s = tohum.wrapping_mul(2654435761).max(1);
        let mut rgb = Vec::with_capacity((w * h * 3) as usize);
        for y in 0..h {
            for x in 0..w {
                s ^= s << 13;
                s ^= s >> 17;
                s ^= s << 5;
                let (fx, fy) = (x as f32 / w as f32, y as f32 / h as f32);
                let taban = 60.0 + 120.0 * fx + 40.0 * (fy * 9.0 + tohum as f32).sin()
                    + 25.0 * (fx * 37.0).sin() * (fy * 23.0).cos();
                let g = (s % 17) as f32 - 8.0;
                for kay in [0.0f32, 15.0, -20.0] {
                    rgb.push((taban + kay + g).clamp(0.0, 255.0) as u8);
                }
            }
        }
        Kare { genislik: w, yukseklik: h, rgb }
    }

    const ID: [u8; 8] = [0xe5, 0xa4, 0xda, 0x60, 0x12, 0x34, 0x17, 0x64];

    #[test]
    fn gom_oku_ayni() {
        let mut k = ornek_kare(1280, 720, 1);
        let psnr = gom(&mut k, &ID).unwrap();
        assert!(psnr > 38.0, "PSNR {psnr}");
        assert_eq!(hamming(&oku(&k).unwrap().kimlik, &ID), 0);
    }

    #[test]
    fn filigransiz_kare_kimlik_vermez() {
        for t in 2..6 {
            let k = ornek_kare(1280, 720, t);
            assert!(hamming(&oku(&k).unwrap().kimlik, &ID) > ESIK);
        }
    }

    #[test]
    fn kirilgan_filigran_saglami_bozmaz() {
        let mut k = ornek_kare(1280, 720, 7);
        gom(&mut k, &ID).unwrap();
        for i in 0..crate::filigran::GOMME_BAYT {
            k.rgb[i] ^= 1;
        }
        assert_eq!(hamming(&oku(&k).unwrap().kimlik, &ID), 0);
    }

    #[test]
    fn parlaklik_ve_gurultu() {
        let mut k = ornek_kare(1280, 720, 3);
        gom(&mut k, &ID).unwrap();
        let mut s = 99u32;
        for p in k.rgb.iter_mut() {
            s ^= s << 13;
            s ^= s >> 17;
            s ^= s << 5;
            *p = (*p as i32 + 10 + (s % 9) as i32 - 4).clamp(0, 255) as u8;
        }
        assert!(hamming(&oku(&k).unwrap().kimlik, &ID) <= ESIK);
    }

    #[test]
    fn kucuk_kare_reddedilir() {
        let k = ornek_kare(200, 100, 1);
        assert!(oku(&k).is_err());
    }
}
