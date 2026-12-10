//  Kameradan tek kare. Yalniz `--features kamera` ile derlenir (nokhwa).
//  Windows'ta Media Foundation, Linux'ta V4L2 kullanir

use crate::goruntu::Kare;
use nokhwa::pixel_format::RgbFormat;
use nokhwa::utils::{CameraIndex, RequestedFormat, RequestedFormatType};
use nokhwa::Camera;

/// `atla`: ilk kareler genelde karanlik/bulanik (otomatik pozlama oturana kadar).
pub fn kare_al(indeks: u32, atla: u32) -> Result<Kare, String> {
    let istek = RequestedFormat::new::<RgbFormat>(RequestedFormatType::AbsoluteHighestResolution);
    let mut kam = Camera::new(CameraIndex::Index(indeks), istek).map_err(|e| e.to_string())?;
    kam.open_stream().map_err(|e| e.to_string())?;
    for _ in 0..atla {
        kam.frame().map_err(|e| e.to_string())?;
    }
    let f = kam.frame().map_err(|e| e.to_string())?;
    let img = f.decode_image::<RgbFormat>().map_err(|e| e.to_string())?;
    let _ = kam.stop_stream();
    Ok(Kare { genislik: img.width(), yukseklik: img.height(), rgb: img.into_raw() })
}
