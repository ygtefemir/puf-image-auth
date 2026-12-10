//  Imza doğrulama. Kart e = SHA-256(ozet || nonce) uzerine imza atar;
//  burada ayni e yeniden hesaplanir ve verify_prehash ile kontrol edilir.

use p256::ecdsa::signature::hazmat::PrehashVerifier;
use p256::ecdsa::{Signature, VerifyingKey};
use sha2::{Digest, Sha256};

/// q: kartin bastigi 64 bayt (x / y). SEC1 icin basina 0x04 eklenir.
pub fn anahtar(q: &[u8]) -> Result<VerifyingKey, String> {
    if q.len() != 64 {
        return Err(format!("Q 64 bayt olmali, {} geldi", q.len()));
    }
    let mut sec1 = [0u8; 65];
    sec1[0] = 0x04;
    sec1[1..].copy_from_slice(q);
    VerifyingKey::from_sec1_bytes(&sec1).map_err(|_| "Q egri uzerinde degil".to_string())
}

pub fn e_hesapla(ozet: &[u8; 32], nonce: &[u8; 16]) -> [u8; 32] {
    let mut h = Sha256::new();
    h.update(ozet);
    h.update(nonce);
    h.finalize().into()
}

pub fn dogrula(vk: &VerifyingKey, ozet: &[u8; 32], nonce: &[u8; 16], imza: &[u8; 64]) -> bool {
    let Ok(sig) = Signature::from_slice(imza) else { return false };
    vk.verify_prehash(&e_hesapla(ozet, nonce), &sig).is_ok()
}
