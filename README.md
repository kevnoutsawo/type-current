<p align="center">
  <img src="data/icons/hicolor/scalable/apps/io.github.typecurrent.svg" width="128" height="128" alt="TypeCurrent Logo">
</p>

<h1 align="center">TypeCurrent</h1>

<p align="center">
  <strong>A modern, elegant font explorer for Linux</strong>
</p>

<p align="center">
  <a href="#features">Features</a> •
  <a href="#installation">Installation</a> •
  <a href="#building">Building</a> •
  <a href="#usage">Usage</a> •
  <a href="#contributing">Contributing</a>
</p>

---

## ✨ Features

🔤 **System Fonts** — Browse all fonts installed on your system with instant preview

📁 **Local Files** — Load and preview font files (`.ttf`, `.otf`, `.woff`, `.woff2`) from anywhere

🌐 **Google Fonts** — Access 1900+ fonts from Google Fonts API with one-click download

🎨 **Beautiful UI** — Built with GTK4 and Libadwaita for a native GNOME experience

⚡ **Fast & Responsive** — Smooth animations, async loading, and instant feedback

💾 **Save Fonts** — Download Google Fonts to your preferred location

## 📸 Screenshots

| Font Grid | Inspector | Google Fonts |
|-----------|-----------|--------------|
| Browse your font collection | Preview with waterfall display | Search & download from Google |

## 🚀 Installation

### From Source

```bash
# Clone the repository
git clone https://github.com/kevnoutsawo/type-current.git
cd type-current

# Build with Meson
meson setup build
meson compile -C build

# Run
./build/src/type-current
```

### Dependencies

- GTK 4.10+
- Libadwaita 1.4+
- Pango
- PangoCairo
- PangoFT2
- FreeType2
- FontConfig
- libcurl
- json-glib

**Ubuntu/Debian:**
```bash
sudo apt install libgtk-4-dev libadwaita-1-dev libpango1.0-dev \
  libfreetype-dev libfontconfig-dev libcurl4-openssl-dev libjson-glib-dev \
  meson ninja-build
```

**Fedora:**
```bash
sudo dnf install gtk4-devel libadwaita-devel pango-devel \
  freetype-devel fontconfig-devel libcurl-devel json-glib-devel \
  meson ninja-build
```

**Arch Linux:**
```bash
sudo pacman -S gtk4 libadwaita pango freetype2 fontconfig curl json-glib meson ninja
```

## 🔧 Building

```bash
# Configure
meson setup build

# Compile
meson compile -C build

# Install (optional)
sudo meson install -C build
```

## 📖 Usage

### System Fonts
Click **System Fonts** in the sidebar to browse all installed fonts.

### Local Files
1. Click **Local Files** in the sidebar
2. Click the **Open** button in the header
3. Select a font file to load

### Google Fonts
1. Click **Google Fonts** in the sidebar
2. Wait for the font list to load
3. Click a font to download and preview
4. Use **Save Font** button to save to your computer

> **Note:** Google Fonts requires an API key. Create a `.env` file:
> ```
> GOOGLE_FONTS_API_KEY=your_api_key_here
> ```
> Get your API key from [Google Cloud Console](https://console.cloud.google.com/).

## 🤝 Contributing

Contributions are welcome! Here's how you can help:

### Getting Started

1. **Fork** the repository
2. **Clone** your fork: `git clone https://github.com/YOUR_USERNAME/type-current.git`
3. **Create a branch**: `git checkout -b feature/amazing-feature`
4. **Make your changes**
5. **Commit**: `git commit -m 'Add amazing feature'`
6. **Push**: `git push origin feature/amazing-feature`
7. **Open a Pull Request**

### Development Setup

```bash
# Build in development mode
meson setup build -Dwarning_level=3
meson compile -C build

# Run with debug output
./build/src/type-current
```

### Code Style

- Use 2-space indentation
- Follow GTK/GLib coding conventions
- Add appropriate comments for complex logic
- Keep functions focused and modular

### Ideas for Contributions

- 🎨 More preview options (character sets, pangrams)
- 🔍 Font search and filtering
- 📊 Font metadata display (glyphs, weights, styles)
- 🌙 Dark mode enhancements
- 🌍 Internationalization (i18n)
- 📦 Flatpak packaging

## 📄 License

This project is licensed under the **MIT** License. See [LICENSE](LICENSE) for details.

## 🙏 Acknowledgments

- [GTK](https://gtk.org/) — The GIMP Toolkit
- [Libadwaita](https://gnome.pages.gitlab.gnome.org/libadwaita/) — Building blocks for modern GNOME apps
- [Google Fonts](https://fonts.google.com/) — Free and open source font library
- The GNOME community for inspiration

---

<p align="center">
  Made with ❤️ for the Linux desktop
</p>
