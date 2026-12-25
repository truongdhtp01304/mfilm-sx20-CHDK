<div align="center">

<img src="docs/images/mfilm.png" width="112" alt="M-Film">

# M-Film CHDK cho Canon PowerShot SX20 IS

**Chụp và tráng ảnh màu phim 3D LUT trực tiếp trên Canon PowerShot SX20 IS (`GM1.02D`).**

Bản port kiểm chứng phần cứng từ [M-Film CHDK](https://github.com/HNGSeries/mfilm-canon-film-simulation-CHDK) cho DIGIC 4 / DryOS r39.<br>
Đọc `.DNG` 12-bit từ CHDK, tráng ảnh 4:3 `S / M / L` ở JPEG Q95, ghi Exif 2.21, sao chép sang `DCIM` và xem toàn màn hình trên VRAM.

[![Camera: Canon SX20 IS](https://img.shields.io/badge/Camera-Canon%20SX20%20IS%20(102d)-181614?style=for-the-badge&labelColor=eca834)](https://github.com/truongdhtp01304/mfilm-sx20-CHDK)
[![Status: Hardware Verified](https://img.shields.io/badge/Status-Hardware%20Verified-2e7d32?style=for-the-badge&labelColor=181614)](#thông-số-đo-trên-máy-thật)

[![CHDK 1.7.0 EXMEM](https://img.shields.io/badge/CHDK-1.7.0%20EXMEM-3b352f)](#cài-đặt-thẻ-nhớ)
[![RAW: 12-bit DNG](https://img.shields.io/badge/RAW-12--bit%20CHDK%20.DNG-3b352f)](#thay-đổi-cho-sx20-is)
[![Films: 8 LUTs](https://img.shields.io/badge/films-8%203D%20LUTs-3b352f)](#cài-đặt-thẻ-nhớ)
[![License: GPL-2.0](https://img.shields.io/badge/license-GPL--2.0-3b352f)](LICENSE)

[English](README.md) · **Tiếng Việt** · [Thay đổi](#thay-đổi-cho-sx20-is) · [Thông số đo](#thông-số-đo-trên-máy-thật) · [Cài đặt](#cài-đặt-thẻ-nhớ) · [Biên dịch](#biên-dịch)

<br>

<img src="docs/images/menu-preview.gif" width="720" alt="M-Film CHDK menu preview">

</div>

> [!NOTE]
> **Ghi công & phạm vi:** Phát triển từ mã nguồn mở [HNGSeries/mfilm-canon-film-simulation-CHDK](https://github.com/HNGSeries/mfilm-canon-film-simulation-CHDK) của [@HNGSeries](https://github.com/HNGSeries) theo giấy phép GPL-2.0. Kho mã này đã lược bỏ tài liệu các dòng máy khác và phần lõi DIGIC 7 để tập trung vào **Canon PowerShot SX20 IS (`102d`)**. Ảnh chụp thực tế ngoài trời sẽ được cập nhật sau.

<p align="center">
  <img src="docs/images/ui-preview-strip.svg" width="100%" alt="M-Film CHDK on-camera UI preview">
</p>

## Thay đổi cho SX20 IS

| Hạng mục | Bản gốc `v0.1.0-alpha.1` | `sx20-pro-v2` trên SX20 IS (`102d`) |
| :--- | :--- | :--- |
| **Đầu vào RAW** | `.CR2` gốc | `.DNG` 12-bit không nén từ CHDK (`src/mfilm_dng.c/.h`, `4008x3012` `RGGB`, `SX20_MATRIX_Q12`) |
| **RAM EXMEM** | `mem_system ~505 KB` (`mem_exmem N/A`) | CHDK 1.7.0 tự biên dịch (`OPT_EXMEM_MALLOC=1`) cấp `3,980 KB` EXMEM (`maxblk 3,951 KB`) |
| **Lỗi sập bước 4** | DryOS `rename()` sập nguồn ở 90% | Bật `jpg_ram` trên `d45` và ghi log truy vết `T-START` đến `T-DONE` |
| **Cỡ ảnh & chất lượng** | `S (720x480)` 3:2, Q75 | Đủ khung 4:3 `S (800x600)`, `M (1280x960)`, `L (1920x1440)` ở JPEG Q95 (4:4:4) |
| **Trần RAM JPEG** | `384 KB` | `S: 512 KB`, `M: 1536 KB`, `L: 3072 KB` (hết lỗi `E-MEM` trên ảnh L khi áp LUT) |
| **EXIF & Canon PLAY** | Chỉ có JFIF trong `A/MFILM/PRINTS/` | Chèn `APP1 Exif 2.21` 144 byte và sao lưu DCF sang `A/DCIM/<folder>/MFx_rrff.JPG` |
| **View print** | Màn hình chữ | Xem toàn màn hình `360x240` `UYVYYY` trên VRAM DIGIC 4; tự nhận `src_w/src_h` từ `band_cb`, đọc thẻ TIFF `0x0112` từ `.DNG`, xoay ảnh dọc về khung `204x240` căn giữa, ghi từ `fb + py * vp_bw`, gọi `vid_bitmap_refresh()` một lần khi vào màn hình |

## Thông số đo trên máy thật

Đo trực tiếp trên **Canon PowerShot SX20 IS (`GM1.02D`)** chạy CHDK `1.7.0 r6358` (`OPT_EXMEM_MALLOC=1`, `DISKBOOT.BIN` `134,537 B`):

- **CPU & I/O (`BENCH.LOG`)**: `71 MIPS` (ARM946E-S), ghi màn hình `12,180 KB/s` (48 FPS), ghi RAM có cache `89,775 KB/s`, ghi thẻ RAW `15,054 KB/s`.
- **Bộ nhớ (`PROBE.LOG`, `MFILM.LOG`)**: `mem_system` giữ ở `499` đến `517 KB` trong khi tráng (ngưỡng sàn `400 KB`). RAM trống tại `T-START` ổn định `1,394` đến `1,401 KB` qua 8 lần tráng `L` liên tiếp.
- **Tốc độ tráng (`L 1920x1440` Q95)**: khoảng 40 giây mỗi ảnh, `peak_ram = 381,029 B`, dung lượng `1.51 MB` đến `2.47 MB`.
- **Độ sắc nét (`MF_1804L` so với `MF_1802S`, chuẩn hóa `1024x768`)**: Laplacian toàn khung tăng từ `175.0` lên `339.2` (`1.9x`), chi tiết nhỏ tăng từ `110.9` lên `583.2` (`5.3x`).
- **Kiểm chứng 3D LUT (`LOOK03.LUT` Gold 200 trên `MF_1806L.jpg`)**: độ bão hòa HSV tăng từ `0.0869` lên `0.1413` (`+62%`), tỷ lệ `R/B` từ `1.0394` lên `1.0648`, vùng sáng `p99` nén từ `248.6` xuống `208.8`.

## Cài đặt thẻ nhớ

1. Chép `DISKBOOT.BIN` (CHDK 1.7.0 build với `OPT_EXMEM_MALLOC=1`) vào `E:\DISKBOOT.BIN` và gạt khóa thẻ SD để tự khởi động.
2. Chép `MFILM.FLT` vào `E:\CHDK\MODULES\MFILM.FLT`.
3. Tải `mfilm-0.2.5-tables.zip` từ [HNGSeries/mfilm-canon-film-simulation/releases](https://github.com/HNGSeries/mfilm-canon-film-simulation/releases) và giải nén `LOOK00.LUT` đến `LOOK07.LUT` (`107,819 B` mỗi tệp) vào `E:\MFILM\LUT\`.
4. Bật `Save RAW` và `DNG format` trong CHDK. Đặt `My Colors` của Canon về `Off/Neutral`, giữ ISO `80` đến `200` (tối đa `400`), tắt Flash. Nếu máy hết pin CMOS, bấm `MENU` tắt bảng `Set Date/Time` trước khi vào `<ALT>`.

## Biên dịch

Dùng `gcc-arm-none-eabi-10.3-2021.10` cùng mã nguồn CHDK `1.7.0` (`-mfloat-abi=soft -mgeneral-regs-only`, không dùng số thực):

```bash
export PATH="$HOME/tools/gcc-arm-none-eabi-10.3-2021.10/bin:$PATH"
cd ~/mfilm-sx20-CHDK
CHDK_SRC="$HOME/chdk-1.7" bash chdk/build_flt.sh build/chdk d45
```

## Giấy phép

GPL-2.0 theo kho gốc [HNGSeries/mfilm-canon-film-simulation-CHDK](https://github.com/HNGSeries/mfilm-canon-film-simulation-CHDK).
