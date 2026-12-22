<div align="center">

<img src="docs/images/logo.png" alt="Zpix Logo" width="88" />

# Zpix

### Lightweight, Native Screenshot, Pin, Offline OCR, In-Image Translation & Reverse Image Search

Screen Capture & Pin · Local PP-OCRv5 · In-Image Overlay Translation · Global Selection Translation · 6-Engine Image Search

<br />

[![Website](https://img.shields.io/badge/Website-zpix.426tao.com-f09015)](https://zpix.426tao.com/?lang=en)
[![Release](https://img.shields.io/github/v/release/Zpix426/Zpix?label=release&color=f09015)](https://github.com/Zpix426/Zpix/releases)
[![Windows](https://img.shields.io/badge/Windows-10%2F11%20x64-0078D6?logo=windows&logoColor=white)](windows/)
[![macOS](https://img.shields.io/badge/macOS-WIP-111827?logo=apple&logoColor=white)](mac/)
[![Language](https://img.shields.io/badge/C%2B%2B-17%20%2F%20Win32-00599C?logo=cplusplus&logoColor=white)](windows/src/)
[![OCR](https://img.shields.io/badge/OCR-PP--OCRv5%20Local-16a34a)](windows/src/ocr_paddle.cpp)
[![License](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

<br />

[简体中文](README.md) · **English**

<br />

**[Official Website (zpix.426tao.com)](https://zpix.426tao.com/?lang=en)** ·
**[Download (Releases)](https://github.com/Zpix426/Zpix/releases)** ·
[Highlights](#highlights) ·
[Quick Start](#quick-start) ·
[Shortcuts](#shortcuts) ·
[Project Structure](#project-structure) ·
[Build from Source](#build-from-source-windows)

<br />

<img src="docs/images/hero-banner.png" alt="Zpix Screenshot Overlay & Compact Toolbar" width="100%" />

</div>

**Zpix** is a desktop productivity tool built to avoid bloated runtimes. The Windows client is written in pure **C++17 / Win32 / GDI+** (zero Electron, zero .NET, zero WebView memory overhead) with a **~1.2 MB** native executable, bundled offline **PP-OCRv5** text recognition, **in-image overlay translation**, **multi-engine parallel translation**, **global selection translation**, **6-engine reverse image search**, and a **pixel-level color picker**.

> [!TIP]
> Out of the box: key-free **BliBli LLM Translate** and **Google Translate** are enabled by default, so screenshot translation, in-image translation, and global selection translation work immediately after installation. You can also connect Zhipu GLM or any OpenAI-compatible API in Settings anytime.

---

## Highlights

<table>
<tr>
<td width="50%" valign="top">
<img src="docs/images/card-img-translate.png" alt="In-Image Overlay Translation" width="100%" />
<p align="center"><b>In-Image Overlay Translation (Press G)</b><br />Detects foreign text paragraphs, samples and erases the background, and typesets translated text in place using matching font weight and colors via ClearType. The selection stays active so you can toggle Translated / Original and pin, copy, or save immediately.</p>
</td>
<td width="50%" valign="top">
<img src="docs/images/card-multi-translate.png" alt="Multi-Engine Parallel Translation & Selection Translate" width="100%" />
<p align="center"><b>Multi-Engine Translation &amp; Global Selection</b><br />Queries multiple providers in parallel (BliBli / Google / Zhipu AI / Custom OpenAI-compatible) with automatic bidirectional detection and floating highlight-to-translate across any desktop app.</p>
</td>
</tr>
<tr>
<td width="50%" valign="top">
<img src="docs/images/card-img-search.png" alt="6-Engine Reverse Image Search" width="100%" />
<p align="center"><b>6-Engine Reverse Image Search (Press S)</b><br />Integrates Yandex (default), Google Lens, Bing Visual Search, Baidu, SauceNAO (illustration source), and Trace.moe (anime frame finder), using 10-minute auto-expiring direct links for privacy.</p>
</td>
<td width="50%" valign="top">
<img src="docs/images/card-settings.png" alt="Instant-Apply Settings & Mixed-DPI Support" width="100%" />
<p align="center"><b>Instant-Apply Settings &amp; Mixed-DPI Dragging</b><br />Clean custom-drawn white settings panel where every change takes effect live without manual saving, engineered for smooth flicker-free dragging across mixed-DPI monitors (100% ↔ 125% / 150% / 200%).</p>
</td>
</tr>
</table>

---

## Core Features

- **Smart Window & Element Detection**: Automatically detects top-level windows, browser/chat cards, and UIA child controls. Scroll the mouse wheel to step through hierarchy levels, then fine-tune with 8 resize handles or arrow keys (`1px` / `5px`).
- **Always-on-Top Pin**: Pin any capture (including annotations or in-image translations) above all windows with cursor-anchored smooth wheel zoom (`10% ~ 800%`), opacity adjustment, quick copy, and save.
- **Pixel-Level Magnifier & Color Picker (Press `C`)**: `15×9` crisp pixel-grid loupe with `Tab` switching across `HEX` / `HEXA` / `RGB` / `RGBA` / `HSL` / `HSLA` and one-click copy.
- **Lightweight Live Annotations**: Movable & tail-rotatable arrows (hover to reveal `+` move grip & rotation handle, hold `Shift` for 15° snap), rectangles, freehand brush mosaic (circular cursor ring, scroll wheel to switch Thin / Medium / Thick), transparent inline text with IME cursor tracking, and customizable widths/colors.
- **Offline Local PP-OCRv5**: Built-in high-accuracy offline ONNX detection and recognition for Chinese, English, Japanese, and more—works instantaneously even without internet access.
- **Automatic Daily Archiving**: Saves captures into `YYYY-MM-DD/Zpix_YYYYMMDD_HHMMSS.png` with optional automatic reveal in Explorer.

---

## Quick Start

### Option 1: Installer (Recommended)

1. Download the latest **`ZpixSetup.exe`** from **[GitHub Releases](https://github.com/Zpix426/Zpix/releases)**.
2. Run the setup wizard (supports custom install directory, desktop shortcut, and launch at startup).
3. On first launch after install, **Settings → Translation** opens automatically:
   - **Zero-config ready**: **BliBli** and **Google Translate** are enabled out of the box.
   - **Optional upgrades**: To enable **Zhipu AI (free GLM-4-Flash)** or **Reverse Image Search (free ImgBB API key)**, click the "Get Free API Key" link in the corresponding panel and paste your key—changes apply immediately.

### Option 2: Silent Deploy / Uninstall

```powershell
# Silent install to a custom directory
ZpixSetup.exe /silent /dir "D:\Apps\Zpix"

# Uninstall (or double-click uninstall.exe / uninstall from Windows Settings)
"C:\Program Files\Zpix\uninstall.exe"
```

---

## Shortcuts

### Global Hotkey (Customizable in Settings)

| Action | Default Hotkey | Description |
| :--- | :--- | :--- |
| **Start Capture** | `F1` | Freeze the virtual desktop and enter smart selection mode |

### Capture Overlay Shortcuts

| Key | Action | Description |
| :--- | :--- | :--- |
| `F2` / `Enter` | **Pin** | Pin the selection on top of all windows (wheel to zoom, `Esc` to close) |
| `F3` | **Extract Text** | Run local PP-OCRv5 and copy recognized text to the clipboard |
| `F4` | **Translate** | Extract text and open the multi-engine parallel translation window |
| `F5` | **Copy Image** | Copy the captured region (with annotations/translation) to the clipboard |
| `G` | **In-Image Translate** | Erase and translate text in place; press again to toggle Translated / Original |
| `S` | **Image Search** | Close overlay and search in browser with default engine (hover icon to switch) |
| `C` | **Color Picker** | Open pixel magnifier; click to copy color, press `Tab` to cycle format |
| `M` / `T` / `R` / `A` | **Annotations** | Brush Mosaic / Text / Rectangle / Movable & Rotatable Arrow |
| `Ctrl + S` | **Save** | Save PNG to the local daily archive directory |
| `Arrows` / `Esc` | **Nudge / Exit** | `1px` nudge (`Ctrl + Arrows` for `5px`); right-click or `Esc` to cancel/exit |

---

## Project Structure

```text
Zpix/
├── windows/                 # Windows native client (C++17 / Win32 / GDI+)
│   ├── src/                 # Core source (overlay, pin, PP-OCRv5, in-image translate, search, settings, setup)
│   ├── third_party/         # ONNX Runtime C/C++ headers & PP-OCRv5 dictionary
│   └── build.bat            # MinGW-w64 one-click build & installer packaging script
├── mac/                     # macOS native client directory (planned / WIP)
├── docs/images/             # Documentation & UI showcase assets
├── .github/workflows/       # GitHub Actions build & Release workflow
├── LICENSE                  # MIT License
├── README.md                # Chinese Documentation (Default)
└── README.en.md             # English Documentation
```

---

## Build from Source (Windows)

### Prerequisites

1. Download and extract **[w64devkit](https://github.com/skeeto/w64devkit/releases)** (MinGW-w64 GCC 13+ toolchain—no heavy Visual Studio installation needed) and add its `bin` folder to `PATH` (or adjust `DEFAULT_TC` in `windows/build.bat`).
2. To bundle the full offline PP-OCRv5 installer, place these runtime files into `windows/build/model/`:
   - `onnxruntime.dll` (ONNX Runtime Windows x64 DLL)
   - `det.onnx` and `rec.onnx` (PP-OCRv5 detection & recognition ONNX models)
   - `ppocr_keys.txt` (included in `windows/third_party/ppocr/ppocr_keys.txt`)

### Build Command

```bat
cd windows
build.bat
```

Outputs are generated in `windows/build/` (and copied to `build/` when running the root `build.bat`):
- `Zpix.exe`: standalone portable executable
- `ZpixSetup.exe`: full single-file installer bundling offline OCR models and uninstaller

---

## 🤝 Acknowledgements

Thanks to the following community platforms for supporting project promotion and discussion (in no particular order):

- [LINUX DO](https://linux.do/)

---

## License

Released under the [MIT License](LICENSE).
