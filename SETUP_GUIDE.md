# راهنمای کامل راه‌اندازی و انتشار CHROMA (نسخه وب + VST3 / Standalone)

این بسته تمام فایل‌های لازم برای انتشار هم‌زمان **نسخه‌ی وب (GitHub Pages)** و **پلاگین دسکتاپ DAW (VST3 / Standalone)** را در یک مخزن واحد دارد.

## ۱. فایل‌های آماده برای Push در گیت‌هاب
- **ریشه‌ی مخزن (برای GitHub Pages):** `index.html`، `manifest.json`، `sw.js`، `og.png`، `README.md`
- **پروژه‌ی پلاگین دسکتاپ (JUCE 8 + C++):** `CMakeLists.txt`، `Source/`، `web/`
- **بیلد خودکار ابری (GitHub Actions):** `.github/workflows/build-vst3.yml`

## ۲. انتشار در گیت‌هاب (۳ قدم ساده)
1. تمام محتویات پوشه‌ی `CHROMA-Complete-Release` را در ریشه‌ی ریپازیتوری `Hybrid-Web-Synthesizer` کپی و **Push** کن.
2. **برای نسخه‌ی وب (PWA + آفلاین):**
   - برو به `Settings → Pages`.
   - منبع را روی `Deploy from a branch` و شاخه‌ی `main` با پوشه‌ی `/ (root)` بگذار و Save کن.
   - نسخه‌ی جدید با **کوک مایکروتونال `.scl`، MIDI Learn، WebMIDI Out، ویرایشگر/ایمپورت Wavetable، مورفینگ پریست A↔B، Song Mode، Stem Rendering (3×)، XY/MPE Pad و PWA** روی آدرس زنده فعال می‌شود!
3. **برای دریافت فایل‌های VST3 / Standalone:**
   - برو به تب **Actions** در گیت‌هاب.
   - Workflow با نام **`Build CHROMA VST3 / Standalone`** خودکار روی **Windows** و **Linux** اجرا می‌شود.
   - پس از پایان بیلد (تیک سبز)، از بخش **Artifacts** فایل ZIP همان سیستم‌عامل را دانلود کن؛ نسخه‌های tagدار با قالب `v*` نیز فایل‌ها را در **GitHub Releases** منتشر می‌کنند.

## ۳. محل کپی کردن پلاگین در سیستم برای DAWها
- **Windows (VST3):** `C:\Program Files\Common Files\VST3\`
- **Linux (VST3):** `~/.vst3/`

---

## English Quick Start
- **Web App (GitHub Pages):** Push the root files (`index.html`, `manifest.json`, `sw.js`) and deploy `main / (root)` under **Settings → Pages**.
- **VST3 / Standalone:** GitHub Actions (`.github/workflows/build-vst3.yml`) builds **Windows** and **Linux** binaries automatically with **JUCE 8.0.4** (6-op FM with all 12 algorithms, 8-partial Modal resonator, dual-bank Wavetable with morph & wavefold, PolyBLEP Analog, SVF LP/BP/HP filter, Stereo Tape Delay, microtonal `.scl` tuning table bridge, and WebView UI).
- The Windows and Linux ZIPs are attached automatically to GitHub Releases for tags matching `v*`.
- **Local CMake Build:**
  ```bash
  cmake -B build -DCMAKE_BUILD_TYPE=Release
  cmake --build build --config Release --parallel
  ```
