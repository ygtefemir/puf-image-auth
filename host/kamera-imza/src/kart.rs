//  Kartla konusma: juart-terminal alt surec olarak calisir; stdin'ine SIGN satiri
//  yazilir, stdout'undan SIGNED/ERR satiri beklenir. Diger satirlar (READY, DBG,
//  juart-terminal'in kendi mesajlari) yalniz ekrana basilir.

use std::io::{BufRead, BufReader, Write};
use std::process::{Child, ChildStdin, Command, Stdio};
use std::sync::mpsc::{self, Receiver};
use std::thread;
use std::time::Duration;

pub struct Kart {
    surec: Child,
    giris: ChildStdin,
    satirlar: Receiver<String>,
    pub ayrinti: bool,
}

impl Kart {
    /// `komut`: juart-terminal'in yolu (ya da test icin baska bir program).
    pub fn ac(komut: &str, argumanlar: &[String]) -> Result<Kart, String> {
        let mut surec = Command::new(komut)
            .args(argumanlar)
            .stdin(Stdio::piped())
            .stdout(Stdio::piped())
            .stderr(Stdio::inherit())
            .spawn()
            .map_err(|e| format!("{komut} baslatilamadi: {e}"))?;
        let giris = surec.stdin.take().unwrap();
        let cikis = surec.stdout.take().unwrap();
        // Okuma ayri is parcaciginda: ana akis zaman asimiyla bekleyebilsin.
        let (tx, rx) = mpsc::channel();
        thread::spawn(move || {
            for satir in BufReader::new(cikis).lines() {
                match satir {
                    Ok(s) => {
                        if tx.send(s).is_err() {
                            break;
                        }
                    }
                    Err(_) => break,
                }
            }
        });
        Ok(Kart { surec, giris, satirlar: rx, ayrinti: false })
    }

    /// ozet / nonce'u imzalatir, (r / s) doner.
    pub fn imzala(&mut self, ozet: &[u8; 32], nonce: &[u8; 16], bekle: Duration)
        -> Result<[u8; 64], String> {
        // Onceden kalmis satirlari (READY vb.) bosalt.
        while let Ok(s) = self.satirlar.try_recv() {
            self.goster(&s);
        }
        let satir = format!("SIGN {}{}\n", hex::encode(ozet), hex::encode(nonce));
        self.giris.write_all(satir.as_bytes()).map_err(|e| format!("yazilamadi: {e}"))?;
        self.giris.flush().map_err(|e| format!("yazilamadi: {e}"))?;

        loop {
            let s = self.satirlar.recv_timeout(bekle)
                .map_err(|_| format!("kart {} s icinde cevap vermedi", bekle.as_secs()))?;
            let s = s.trim();
            if let Some(h) = s.strip_prefix("SIGNED ") {
                let b = hex::decode(h.trim()).map_err(|_| "SIGNED hex degil".to_string())?;
                return b.try_into().map_err(|_| "SIGNED 64 bayt degil".to_string());
            }
            if let Some(sebep) = s.strip_prefix("ERR ") {
                return Err(format!("kart hata dondu: {sebep}"));
            }
            self.goster(s);
        }
    }

    fn goster(&self, s: &str) {
        if self.ayrinti {
            println!("  [kart] {s}");
        }
    }
}

impl Drop for Kart {
    fn drop(&mut self) {
        let _ = self.surec.kill();
        let _ = self.surec.wait();
    }
}
