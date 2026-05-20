<p align="center">
  <img src="https://img.shields.io/badge/version-1.0-blue?style=for-the-badge" alt="Version 1.0">
  <img src="https://img.shields.io/badge/Qt-6.8-green?style=for-the-badge" alt="Qt 6.8">
  <img src="https://img.shields.io/badge/license-GPLv3-red?style=for-the-badge" alt="License GPL v3">
  <img src="https://img.shields.io/badge/platform-linux-lightgrey?style=for-the-badge" alt="Linux">
</p>

<h1 align="center">📦 SnapWrapDZ - Package Builder</h1>

<p align="center">
  <strong>Build & Package your projects (Python, C++, Go) into AppImage, .deb, .rpm, .pkg.tar.zst or standalone executables</strong><br>
  <strong>حوّل مشاريعك إلى حزم جاهزة للتوزيع بنقرة واحدة</strong>
</p>

---

## 🌐 English

### 📋 Overview

SnapWrapDZ is a cross-format **package builder** with a clean Qt6 GUI. It takes your source project and outputs a ready-to-distribute executable or package — no terminal commands needed.

### ✨ Features

| Feature | Description |
|---------|-------------|
| 🐍 **Python** | Auto‑detects imports, creates venv, runs PyInstaller, builds AppImage |
| ⚙️ **C++ / Qt** | Detects CMake/Makefile/main.cpp, compiles, packages |
| 🐹 **Go** | Runs `go build`, outputs binary or AppImage |
| 📦 **Output Formats** | AppImage • `.deb` • `.rpm` • `.pkg.tar.zst` • Executable |
| 🐳 **Docker Build** | Build inside a container for clean, reproducible results |
| 🔑 **GPG Signing** | Sign your packages with a GPG key |
| 🌙 **Dark Mode** | Built-in dark theme toggle |
| 🌐 **Arabic / English** | Full bilingual UI with RTL support for Arabic |
| 🧹 **One‑click Clean** | Removes build/venv/pyinstaller and other junk |
| 📋 **Log Viewer** | Real‑time build log with search, filter levels, and copy |
| 🚫 **Cancel Build** | Stop any running build with a single click |
| 💾 **Persistent Settings** | Remembers your project paths, language, theme |

### 🛠️ Requirements

#### Build Requirements (to compile SnapWrapDZ)

| Tool | Command |
|------|---------|
| **Qt 6** (Widgets) or Qt 5.15 | `sudo apt install qt6-base-dev` |
| **CMake 3.14+** | `sudo apt install cmake` |
| **C++17 compiler** (g++, clang++) | `sudo apt install g++` |

#### Runtime Requirements (to use SnapWrapDZ)

| Tool | Required For | Install Command |
|------|-------------|-----------------|
| `python3` + `pip` | Python project builds | `sudo apt install python3 python3-pip` |
| `go` | Go project builds | [https://go.dev/dl/](https://go.dev/dl/) |
| `dpkg-deb` | `.deb` packaging | `sudo apt install dpkg-dev` |
| `rpmbuild` | `.rpm` packaging | `sudo apt install rpm` |
| `fakeroot` | `.pkg.tar.zst` packaging | `sudo apt install fakeroot` |
| `tar` | `.pkg.tar.zst` packaging | `sudo apt install tar` |
| `docker` | Docker builds | [Install Docker](https://docs.docker.com/engine/install/) |

> **Note:** `appimagetool` and `linuxdeploy` are automatically downloaded via the **⬇️ Update Tools** button inside the app.

#### Per-distribution Commands

| Distribution | Install All Dependencies |
|-------------|--------------------------|
| **Debian / Ubuntu** | `sudo apt install qt6-base-dev cmake g++ python3 python3-pip dpkg-dev rpm fakeroot` |
| **Fedora** | `sudo dnf install qt6-qtbase-devel cmake gcc-c++ python3 python3-pip dpkg-devel rpm-build fakeroot` |
| **Arch Linux** | `sudo pacman -S qt6-base cmake gcc python python-pip dpkg rpm-tools fakeroot tar` |

### 📦 Installation

#### Download Pre-built Binary

Download the latest AppImage from the [Releases page](https://github.com/linuxlaghouatalgeria/SnapWrapDZ/releases).

```bash
# Make it executable and run
chmod +x SnapWrapDZ-x86_64.AppImage
./SnapWrapDZ-x86_64.AppImage
```

#### Build from Source

```bash
# Clone
git clone https://github.com/linuxlaghouatalgeria/SnapWrapDZ.git
cd SnapWrapDZ

# Build
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . -j$(nproc)

# Run
./SnapWrapDZ
```

### 🚀 Usage

**Quick start:**
1. Select **Project Type** (python, cpp, go)
2. Choose your **project folder** or main file
3. Enter developer info (name, email, website)
4. Click **🛠️ Build Executable**
5. Select an executable or binary
6. Choose **Format** (AppImage / .deb / .rpm / .pkg.tar.zst)
7. Click **📦 Build & Package**

**Keyboard shortcuts:**
- `Ctrl+S` — Save project
- `Ctrl+O` — Open project
- `F5` — Build executable

### 📁 Project Structure

```
SnapWrapDZ/
├── CMakeLists.txt
├── src/
│   ├── main.cpp
│   ├── mainwindow.cpp / .h    # GUI
│   ├── builder.cpp / .h       # Build & packaging logic
│   ├── settings.cpp / .h      # Persistent settings
│   └── translations.cpp / .h  # AR/EN translations
├── tests/                     # Unit tests
├── .github/workflows/         # CI configuration
├── icons/                     # App icons
├── LICENSE                    # GPL v3 license
└── README.md
```

---

## 🌍 العربية

### 📋 نظرة عامة

**SnapWrapDZ** هو أداة رسومية تبني وتغلف مشاريعك البرمجية إلى حزم جاهزة للتوزيع. يدعم لغات Python و C++ و Go، ويُخرج لك ملف AppImage أو حزمة .deb أو .rpm أو .pkg.tar.zst بضغطة زر.

### ✨ الميزات

| الميزة | الشرح |
|--------|-------|
| 🐍 **Python** | يكشف المكتبات تلقائيًا، ينشئ بيئة افتراضية، يستخدم PyInstaller، ويبني AppImage |
| ⚙️ **C++ / Qt** | يكشف CMakeLists.txt أو Makefile أو main.cpp، يترجم ويغلف |
| 🐹 **Go** | يشغل `go build` ويخرج ملف تنفيذي أو AppImage |
| 📦 **صيغ الإخراج** | AppImage • `.deb` • `.rpm` • `.pkg.tar.zst` • ملف تنفيذي |
| 🐳 **بناء بـ Docker** | بناء داخل حاوية لنتائج نظيفة وقابلة للتكرار |
| 🔑 **توقيع GPG** | توقيع الحزم بمفتاح GPG |
| 🌙 **الوضع الداكن** | واجهة داكنة مدمجة قابلة للتفعيل |
| 🌐 **عربي / إنجليزي** | واجهة ثنائية اللغة كاملة مع دعم الكتابة من اليمين |
| 🧹 **تنظيف بنقرة** | يمسح مجلدات build/venv/pyinstaller |
| 📋 **سجل البناء** | عرض فوري مع بحث وتصفية ونسخ |
| 🚫 **إلغاء البناء** | أوقف أي بناء جارٍ بنقرة واحدة |
| 💾 **حفظ الإعدادات** | يتذكر مسارات المشروع واللغة والثيم |

### 🛠️ متطلبات البناء (لترجمة البرنامج)

| الأداة | الأمر |
|--------|-------|
| **Qt 6** (Widgets) أو Qt 5.15 | `sudo apt install qt6-base-dev` |
| **CMake 3.14+** | `sudo apt install cmake` |
| **مترجم C++17** (g++, clang++) | `sudo apt install g++` |

### 🛠️ متطلبات التشغيل (لاستخدام SnapWrapDZ)

| الأداة | ضرورية لـ | أمر التثبيت |
|--------|-----------|-------------|
| `python3` + `pip` | بناء مشاريع Python | `sudo apt install python3 python3-pip` |
| `go` | بناء مشاريع Go | [https://go.dev/dl/](https://go.dev/dl/) |
| `dpkg-deb` | حزم `.deb` | `sudo apt install dpkg-dev` |
| `rpmbuild` | حزم `.rpm` | `sudo apt install rpm` |
| `fakeroot` | حزم `.pkg.tar.zst` | `sudo apt install fakeroot` |
| `tar` | حزم `.pkg.tar.zst` | `sudo apt install tar` |
| `docker` | البناء بـ Docker | [تثبيت Docker](https://docs.docker.com/engine/install/) |

> **ملاحظة:** `appimagetool` و `linuxdeploy` يُحمّلان تلقائيًا عبر زر **⬇️ تحديث الأدوات** داخل البرنامج.

#### أوامر التثبيت حسب التوزيعة

| التوزيعة | أمر تثبيت جميع المتطلبات |
|----------|--------------------------|
| **Debian / Ubuntu** | `sudo apt install qt6-base-dev cmake g++ python3 python3-pip dpkg-dev rpm fakeroot` |
| **Fedora** | `sudo dnf install qt6-qtbase-devel cmake gcc-c++ python3 python3-pip dpkg-devel rpm-build fakeroot` |
| **Arch Linux** | `sudo pacman -S qt6-base cmake gcc python python-pip dpkg rpm-tools fakeroot tar` |

### 📦 التثبيت

#### تحميل ملف AppImage جاهز

حمّل أحدث إصدار من [صفحة الإصدارات](https://github.com/linuxlaghouatalgeria/SnapWrapDZ/releases).

```bash
# اجعله قابلاً للتنفيذ ثم شغّله
chmod +x SnapWrapDZ-x86_64.AppImage
./SnapWrapDZ-x86_64.AppImage
```

#### البناء من المصدر

```bash
# استنساخ المستودع
git clone https://github.com/linuxlaghouatalgeria/SnapWrapDZ.git
cd SnapWrapDZ

# بناء
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . -j$(nproc)

# تشغيل
./SnapWrapDZ
```

### 🚀 طريقة الاستخدام

**البداية السريعة:**
1. اختر **نوع المشروع** (python, cpp, go)
2. حدد **مجلد المشروع** أو الملف الرئيسي
3. أدخل معلومات المطور (الاسم، البريد، الموقع)
4. اضغط **🛠️ بناء ملف تنفيذي**
5. اختر ملفًا تنفيذيًا
6. اختر **الصيغة** (AppImage / .deb / .rpm / .pkg.tar.zst)
7. اضغط **📦 بناء وتغليف**

**اختصارات لوحة المفاتيح:**
- `Ctrl+S` — حفظ المشروع
- `Ctrl+O` — فتح المشروع
- `F5` — بناء ملف تنفيذي

### 📁 هيكل المشروع

```
SnapWrapDZ/
├── CMakeLists.txt
├── src/
│   ├── main.cpp
│   ├── mainwindow.cpp / .h    # الواجهة الرسومية
│   ├── builder.cpp / .h       # منطق البناء والتغليف
│   ├── settings.cpp / .h      # الإعدادات
│   └── translations.cpp / .h  # الترجمة عربي/إنجليزي
├── tests/                     # اختبارات
├── .github/workflows/         # إعدادات CI
├── icons/                     # أيقونات التطبيق
├── LICENSE                    # رخصة GPL v3
└── README.md
```

---

### 👤 Developer / المطور

**linuxlaghouatalgeria** — [GitHub](https://github.com/linuxlaghouatalgeria)

---

<p align="center">
  <strong>SnapWrapDZ</strong> — <em>Build once, run everywhere 🇩🇿</em>
</p>
