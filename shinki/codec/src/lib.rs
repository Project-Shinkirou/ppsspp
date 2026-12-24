//! Conversion at the C++ libretro boundary. Device I/O stays in the host.
use std::slice;

/// # Safety
/// Input and output must be disjoint buffers valid for the supplied lengths.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn shinki_retro_decode(
    cp932: bool,
    data: *const u8,
    size: usize,
    dst: *mut u16,
    capacity: usize,
) -> usize {
    if data.is_null() || dst.is_null() || size > 4096 || capacity > 4096 {
        return 0;
    }
    let bytes = unsafe { slice::from_raw_parts(data, size) };
    let codec = if cp932 {
        encoding_rs::SHIFT_JIS
    } else {
        encoding_rs::UTF_8
    };
    let Some(text) = codec.decode_without_bom_handling_and_without_replacement(bytes) else {
        return 0;
    };
    let out = unsafe { slice::from_raw_parts_mut(dst, capacity) };
    let mut used = 0;
    for unit in text.encode_utf16() {
        let Some(slot) = out.get_mut(used) else {
            return 0;
        };
        *slot = unit;
        used += 1;
    }
    used
}

/// # Safety
/// Source contains size UTF-16 units, destination has capacity bytes, without aliasing.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn shinki_retro_utf8(
    src: *const u16,
    size: usize,
    dst: *mut u8,
    capacity: usize,
) -> usize {
    if src.is_null() || dst.is_null() || size > 4096 || capacity > 16384 {
        return 0;
    }
    let units = unsafe { slice::from_raw_parts(src, size) };
    let out = unsafe { slice::from_raw_parts_mut(dst, capacity) };
    let mut used = 0;
    for c in char::decode_utf16(units.iter().copied()) {
        let Ok(c) = c else {
            return 0;
        };
        if used + c.len_utf8() > capacity {
            return 0;
        }
        used += c.encode_utf8(&mut out[used..]).len();
    }
    used
}

