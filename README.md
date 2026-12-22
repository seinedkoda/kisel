# Kisel

Efficient launch of Windows programs

*Translations*: **[Русский](docs/README_RU.md)**

![screenshot](resources/banner.png)

![C++](https://img.shields.io/badge/c++-%2300599C.svg?style=for-the-badge&logo=c%2B%2B&logoColor=white)
![Qt](https://img.shields.io/badge/Qt-%23217346.svg?style=for-the-badge&logo=Qt&logoColor=white)
![CMake](https://img.shields.io/badge/CMake-%23008FBA.svg?style=for-the-badge&logo=cmake&logoColor=white)
![Flatpak](https://img.shields.io/badge/flatpak-%234A90D9.svg?style=for-the-badge&logo=flatpak&logoColor=white)
![Arch](https://img.shields.io/badge/Arch%20Linux-1793D1?logo=arch-linux&logoColor=fff&style=for-the-badge)
![Debian](https://img.shields.io/badge/Debian-D70A53?style=for-the-badge&logo=debian&logoColor=white)
![Fedora](https://img.shields.io/badge/Fedora-294172?style=for-the-badge&logo=fedora&logoColor=white)

## Project goal 🚩
Provide an instant-run Windows executable files program in a compiled language with minimal internet connectivity and few dependencies, avoiding the bloat of typical game launchers with abstract library system, that force you to navigate complex menus just to launch *exe*.

*> Just select the .exe file and run it.*

Standard Linux `.desktop` shortcuts are used to store and manage the executable files. For users who prefer a library-style interface, an optional mode is available in the settings.

## Highlights 🍒
- Built using **C++/Qt6 Widgets**
- Supports multiple launch platforms:
  - **[UMU](https://github.com/Open-Wine-Components/umu-launcher)** — for running games without Steam
  - **Steam** — for running games via Steam using Proton
  - **Wine** — the classic method for running Windows applications

- Supports various types of prefixes:
  - **Shared** — from a common list
  - **Individual** — based on the executable file's path
  - **Portable** — creates a `.kisel-prefix` directory next to the executable file
  - **Custom** — allows you to specify your own path to a prefix

- Configuration can be applied globally or individually per prefix
- Compatibility tool download window
- Supported compatibility tools for download:
  - [**Proton-GE**](https://github.com/GloriousEggroll/proton-ge-custom) (default)
  - [**Proton-CachyOS**](https://github.com/CachyOS/proton-cachyos)
- Tree-based model for `.desktop` shortcuts
- Management of created shortcuts:
  - Menu
  - Desktop
  - Application library
- Installation of additional DLLs and fonts for a prefix
- WOW64 enabled by default, with no 32-bit dependencies required
- OnlineFix Support (Disabled by default)
- Configuration of the following settings:
  - Selection of the launch platform
  - Environment variable configuration
  - Automatic runtime updates
  - MangoHud
  - Gamescope (Flatpak is not supported)
  - OBS Vulkan Game Capture
  - Xalia
  - NVAPI
  - Wayland driver
  - HDR
  - SDL Input
  - GAMEID
  - Use of the Steam environment
  - WOW64
  - OnlineFix
  - And some others...

## Installation 📦

### Flatpak (Universal)
<a href='https://flathub.org/apps/io.github.seinedkoda.kisel'>
    <img width='240' alt='Get it on Flathub' src='https://flathub.org/api/badge?locale=en'/>
</a>

### Arch Linux
**[Install from the AUR](https://aur.archlinux.org/packages/kisel)**
```bash
yay -S kisel
```

or

**[Download the latest version of .pacman](https://github.com/seinedkoda/kisel/releases/latest)**
```bash
sudo pacman -U kisel-*.pacman
```

### Debian
**[Download the latest version of .deb](https://github.com/seinedkoda/kisel/releases/latest)**
```bash
sudo apt install ./kisel-*.deb
```

### Fedora
**[Download the latest version of .rpm](https://github.com/seinedkoda/kisel/releases/latest)**
```bash
sudo dnf install ./kisel-*.rpm
```

### Build from source
- **Dependencies:**
  - qt6-base
  - qt6-svg
  - icoutils
  - python
- **Make dependencies:**
  - cmake
  - qt6-tools
  - vulkan-headers
- **Optional dependencies:**
  - winetricks
  - mangohud
  - obs-vkcapture

```bash
git clone https://github.com/seinedkoda/kisel.git
cd kisel
cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build
```

## Support 🥴

**[Boosty](https://boosty.to/seinedk/donate)**

## License 📖
This project is licensed under the **GNU General Public License v3.0** (GPLv3).
For more information, see the file [LICENSE](LICENSE).

### Third-Party Resources

- **[Papirus Icon Theme](https://github.com/PapirusDevelopmentTeam/papirus-icon-theme)** - fallback icons theme
  - **Author:** Papirus Development Team
  - **License:** [GNU General Public License v3.0 (GPLv3)](resources/icons/thirdparty/Papirus/LICENSE)
  - **Changes:** Changed index.theme, removed unused icons