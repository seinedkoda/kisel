# Кисель

Эффективный запуск Windows программ

![screenshot](../resources/banner-ru.png)

![C++](https://img.shields.io/badge/c++-%2300599C.svg?style=for-the-badge&logo=c%2B%2B&logoColor=white)
![Qt](https://img.shields.io/badge/Qt-%23217346.svg?style=for-the-badge&logo=Qt&logoColor=white)
![CMake](https://img.shields.io/badge/CMake-%23008FBA.svg?style=for-the-badge&logo=cmake&logoColor=white)
![Flatpak](https://img.shields.io/badge/flatpak-%234A90D9.svg?style=for-the-badge&logo=flatpak&logoColor=white)
![Arch](https://img.shields.io/badge/Arch%20Linux-1793D1?logo=arch-linux&logoColor=fff&style=for-the-badge)
![Debian](https://img.shields.io/badge/Debian-D70A53?style=for-the-badge&logo=debian&logoColor=white)
![Fedora](https://img.shields.io/badge/Fedora-294172?style=for-the-badge&logo=fedora&logoColor=white)

## Цель проекта 🚩
Предоставить программу моментального запуска исполняемых файлов Windows на компилируемом языке с минимальным интернет подключением и зависимостями, не превращая её в ещё один игровой лаунчер с добавлением *exe* через множество сложных меню со своей абстрактной библиотекой.

*> Просто выбери exe-файл и запускай.*

Для хранения исполняемых файлов и их управления используются привычные для Linux ярлыки `.desktop`. Для пользователей привыкших к библиотеке есть дополнительный режим в настройках.

## Основное🍒
- Построен на **C++/Qt6 Widgets**
- Доступно несколько платформ для запуска:
  - **[UMU](https://github.com/Open-Wine-Components/umu-launcher)** — запуск игр без Steam
  - **Steam** — запуск игр через Steam с помощью Proton
  - **Wine** — классический способ запуска Windows программ

- Использование префиксов разных типов:
  - **Общий** — из общего списка
  - **Индивидуальный** — на основе пути исполняемого файла
  - **Портативный** — создает `.kisel-prefix` рядом с исполняемым файлом
  - **Свой** — указать свой путь до префикса

- Настраивать можно глобально или индивидуально для префикса
- Окно загрузки средств совместимости
- Доступные для загрузки средства совместимости:
    - [**Proton-GE**]([Proton-GE](https://github.com/GloriousEggroll/proton-ge-custom)) (по умолчанию)
    - [**Proton-CachyOS**]([Proton-CachyOS](https://github.com/CachyOS/proton-cachyos))
- Древовидная модель ярлыков `.desktop`
- Управление созданными ярлыкми:
  - Меню
  - Рабочий стол
  - Библиотека приложения
- Установка дополнительных dll и шрифтов для префикса
- WOW64 по умолчанию и отсутствие 32-битных зависимостей
- Поддержка OnlineFix (Отключено по умолчанию)
- Настройка следующих параметров:
    - Выбор платформы запуска
    - Настройка переменных окружения
    - Автоматическое обновление среды выполнения
    - MangoHud
    - Gamescope (Flatpak не поддерживается)
    - OBS Vulkan Game Capture
    - Xalia
    - NVAPI
    - Драйвер Wayland
    - HDR
    - SDL Input
    - GAMEID
    - Использование среды Steam
    - WOW64
    - OnlineFix
    - И ещё некоторые...

## Установка 📦

### Flatpak (Универсальный)
<a href='https://flathub.org/apps/io.github.seinedkoda.kisel'>
    <img width='240' alt='Get it on Flathub' src='https://flathub.org/api/badge?locale=ru'/>
</a>

### Arch Linux
**[Установка из AUR](https://aur.archlinux.org/packages/kisel)**
```bash
yay -S kisel
```

или

**[Загрузите последнюю версию .pacman](https://github.com/seinedkoda/kisel/releases/latest)**
```bash
sudo pacman -U kisel-*.pacman
```

### Debian
**[Загрузите последнюю версию .deb](https://github.com/seinedkoda/kisel/releases/latest)**
```bash
sudo apt install ./kisel-*.deb
```

### Fedora
**[Загрузите последнюю версию .rpm](https://github.com/seinedkoda/kisel/releases/latest)**
```bash
sudo dnf install ./kisel-*.rpm
```

### Сборка из исходного кода
- **Зависимости:**
  - qt6-base
  - qt6-svg
  - icoutils
  - python
- **Зависимости для сборки:**
  - cmake
  - qt6-tools
  - vulkan-headers
- **Опциональные зависимости:**
  - winetricks
  - mangohud
  - obs-vkcapture

```bash
git clone https://github.com/seinedkoda/kisel.git
cd kisel
cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build
```

## Поддержать 🥴

**[Boosty](https://boosty.to/seinedk/donate)**

## Лицензия 📖
Данный проект распространяется под лицензией **GNU General Public License v3.0** (GPLv3).
Для получения дополнительной информации см. файл [LICENSE](LICENSE).

### Сторонние ресурсы

- **[Papirus Icon Theme](https://github.com/PapirusDevelopmentTeam/papirus-icon-theme)** - запасной набор иконок
  - **Автор:** Papirus Development Team
  - **Лицензия:** [GNU General Public License v3.0 (GPLv3)](resources/icons/thirdparty/Papirus/LICENSE)
  - **Изменения:** Изменён index.theme, убраны неиспользуемые иконки
