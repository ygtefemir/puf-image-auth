//  Kirilgan LSB filigrani: nonce ve imza karenin ilk baytlarinin en dusuk bitlerine gomulur.
// 
//  Yuk (84 bayt = 672 bit):  "PUF1" (4) || nonce (16) || imza r||s (64)
//  Yer: RGB dizisinin ilk 672 bayti (R,G,B,R,G,B,... sirasiyla), her bayta 1 bit,
//       yuk baytinin en anlamli biti önce.
//  Özet bu 672 baytin LSB'sini hesaba katmaz (goruntu::ozet), geri kalan her bit ozete girer.
//  Boylece gömme imzayi bozmaz; kareye yapilan baska her degisiklik
//  özeti degiştirir ve doğrulama başarısız olur. Kayıpsız format (PNG) sart: JPEG LSB'leri bozar.

pub const SIHIR: &[u8; 4] = b"PUF1";
pub const YUK_BAYT: usize = 4 + 16 + 64;
pub const GOMME_BAYT: usize = YUK_BAYT * 8; // kullanilan RGB bayti (her birine 1 bit)

pub struct Yuk {
    pub nonce: [u8; 16],
    pub imza: [u8; 64],
}

fn yuk_baytlari(y: &Yuk) -> [u8; YUK_BAYT] {
    let mut b = [0u8; YUK_BAYT];
    b[..4].copy_from_slice(SIHIR);
    b[4..20].copy_from_slice(&y.nonce);
    b[20..].copy_from_slice(&y.imza);
    b
}

/// Yuku kareye gomer (yalniz ilk GOMME_BAYT baytin LSB'si degisir).
pub fn gom(rgb: &mut [u8], y: &Yuk) -> Result<(), String> {
    if rgb.len() < GOMME_BAYT {
        return Err(format!("kare cok kucuk: {} bayt, en az {} gerekli", rgb.len(), GOMME_BAYT));
    }
    let b = yuk_baytlari(y);
    for i in 0..GOMME_BAYT {
        let bit = (b[i / 8] >> (7 - i % 8)) & 1;
        rgb[i] = (rgb[i] & 0xFE) | bit;
    }
    Ok(())
}

/// Yuku kareden okur. Sihirli baslik yoksa filigran yok sayilir.
pub fn oku(rgb: &[u8]) -> Result<Yuk, String> {
    if rgb.len() < GOMME_BAYT {
        return Err("kare filigran icin cok kucuk".into());
    }
    let mut b = [0u8; YUK_BAYT];
    for i in 0..GOMME_BAYT {
        b[i / 8] |= (rgb[i] & 1) << (7 - i % 8);
    }
    if &b[..4] != SIHIR {
        return Err("filigran bulunamadi (baslik 'PUF1' degil)".into());
    }
    let mut y = Yuk { nonce: [0; 16], imza: [0; 64] };
    y.nonce.copy_from_slice(&b[4..20]);
    y.imza.copy_from_slice(&b[20..]);
    Ok(y)
}

#[cfg(test)]
mod test {
    use super::*;
    use crate::dogrula;
    use crate::goruntu::{ozet, Kare};
    use p256::ecdsa::signature::hazmat::PrehashSigner;
    use p256::ecdsa::{Signature, SigningKey};

    // Kart yerine: rastgele bir anahtarla e = SHA-256(ozet || nonce) imzala, karta gom.
    fn imzali_kare() -> (Kare, Vec<u8>) {
        let mut rgb = vec![0u8; 64 * 48 * 3];
        getrandom::getrandom(&mut rgb).unwrap();
        let mut k = Kare { genislik: 64, yukseklik: 48, rgb };
        let mut tohum = [0u8; 32];
        getrandom::getrandom(&mut tohum).unwrap();
        let sk = SigningKey::from_slice(&tohum).unwrap();
        let q = sk.verifying_key().to_encoded_point(false).as_bytes()[1..].to_vec();
        let mut nonce = [0u8; 16];
        getrandom::getrandom(&mut nonce).unwrap();
        let e = dogrula::e_hesapla(&ozet(&k), &nonce);
        let sig: Signature = sk.sign_prehash(&e).unwrap();
        let imza: [u8; 64] = sig.to_bytes().into();
        gom(&mut k.rgb, &Yuk { nonce, imza }).unwrap();
        (k, q)
    }

    fn gecerli(k: &Kare, q: &[u8]) -> bool {
        let vk = dogrula::anahtar(q).unwrap();
        match oku(&k.rgb) {
            Ok(y) => dogrula::dogrula(&vk, &ozet(k), &y.nonce, &y.imza),
            Err(_) => false,
        }
    }

    #[test]
    fn gom_oku_ayni() {
        let mut rgb = vec![0x55u8; GOMME_BAYT + 10];
        let y = Yuk { nonce: [7; 16], imza: [0xA5; 64] };
        gom(&mut rgb, &y).unwrap();
        let z = oku(&rgb).unwrap();
        assert_eq!(z.nonce, y.nonce);
        assert_eq!(z.imza, y.imza);
        assert!(rgb[GOMME_BAYT..].iter().all(|&b| b == 0x55)); // gerisine dokunulmadi
    }

    #[test]
    fn gomme_ozeti_degistirmez() {
        let mut rgb = vec![0u8; 64 * 48 * 3];
        getrandom::getrandom(&mut rgb).unwrap();
        let mut k = Kare { genislik: 64, yukseklik: 48, rgb };
        let once = ozet(&k);
        gom(&mut k.rgb, &Yuk { nonce: [1; 16], imza: [2; 64] }).unwrap();
        assert_eq!(once, ozet(&k));
    }

    #[test]
    fn temiz_kare_gecerli() {
        let (k, q) = imzali_kare();
        assert!(gecerli(&k, &q));
    }

    #[test]
    fn piksel_degisince_gecersiz() {
        let (mut k, q) = imzali_kare();
        k.rgb[5000] ^= 0x80; // filigran disinda bir piksel
        assert!(!gecerli(&k, &q));
    }

    #[test]
    fn filigran_disi_lsb_degisince_gecersiz() {
        let (mut k, q) = imzali_kare();
        k.rgb[GOMME_BAYT] ^= 1; // ilk korunan bayt
        assert!(!gecerli(&k, &q));
    }

    #[test]
    fn filigran_biti_degisince_gecersiz() {
        let (mut k, q) = imzali_kare();
        k.rgb[4 * 8 + 3] ^= 1; // nonce'un bir biti
        assert!(!gecerli(&k, &q));
        let (mut k, q) = imzali_kare();
        k.rgb[GOMME_BAYT - 1] ^= 1; // imzanin son biti
        assert!(!gecerli(&k, &q));
    }

    #[test]
    fn baska_anahtar_gecersiz() {
        let (k, _) = imzali_kare();
        let (_, q2) = imzali_kare();
        assert!(!gecerli(&k, &q2));
    }

    #[test]
    fn filigransiz_kare_reddedilir() {
        let k = Kare { genislik: 64, yukseklik: 48, rgb: vec![0u8; 64 * 48 * 3] };
        assert!(oku(&k.rgb).is_err());
    }
}
