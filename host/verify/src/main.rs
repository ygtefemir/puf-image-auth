use p256::ecdsa::Error;
use p256::ecdsa::Signature;
use p256::ecdsa::VerifyingKey;
use p256::ecdsa::signature::hazmat::PrehashVerifier;
use hex::decode;
const Q : &str = "bfdfc74f03762c19fb19947cdedc8fa8502aa7389afe9476c5289de231605d7789c20ff49681c08ca576e8b660b5e4002f8f7ba8b063d78827f6a47aa6655e65";
const SIG : &str = "836cc094e75be155bab652aed5fde072cfdf19f3269718b6d221d89b1896d1c036e977406b62d14102394561efed025433ed7280b379036a53206c18d0f9a9de";
const HASH : &str = "7fdc9f4717c5fe66df286c700fab969b4d6209d03aa84624c5f8f58c17c9c058";
//Merhaba hash
const FAULTY_HASH : &str = "7fdc9f4717c5fe66df286c700fab969b4d6209d03aa84624c5f8f58c17c9c057";

fn main() {
    println!("Hello, world!");
    println!("{:#?}",verify(&decode(Q).unwrap()[..],&decode(SIG).unwrap()[..], &decode(HASH).unwrap()[..]));
    println!("{:#?}",verify(&decode(Q).unwrap()[..],&decode(SIG).unwrap()[..], &decode(FAULTY_HASH).unwrap()[..]));
}

fn verify(q_bytes : &[u8], sig_bytes : &[u8], hash : &[u8]) -> Result<(), Error> {
    let mut q_sec = [0u8; 65];
    q_sec[0] = 0x04; //sec1, first byte to declare uncompressed pub key 
    q_sec[1..].copy_from_slice(q_bytes);
    let q = VerifyingKey::from_sec1_bytes(&q_sec)?;
    let sig = Signature::from_slice(sig_bytes)?;

    return q.verify_prehash(hash,&sig);
}
