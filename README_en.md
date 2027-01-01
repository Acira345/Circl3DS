[Español](README.md) · **English** · [Polski](README_pl.md) · [Русский](README_ru.md) · [Deutsch](README_de.md)

# Circl3DS 🌸

**Circl3DS** is a high-performance standalone rhythm game and engine for the **Nintendo 3DS, 2DS, New 3DS, and New 2DS** console family, programmed from scratch in C++11 using `libctru`, `Citro2D`, and `Citro3D`, featuring full compatibility with community beatmaps in `.osz` and `.osu` formats.

The game is optimized to run at a rock-solid **60 FPS** even on original (Old 3DS) consoles, taking full advantage of the dual screens, touchscreen stylus, and **real stereoscopic 3D depth**.

---

### 📲 Quick Install (.CIA) — v4.2.0

Scan the QR code below from **FBI** on your console (`Remote Install` ➔ `Scan QR Code`) to download and install `circl3ds.cia` over Wi-Fi, or download `.cia` / `.3dsx` from [Releases v4.2.0](https://github.com/Acira345/Circl3DS/releases/tag/4.2):

<div align="center">
  <img width="400" height="400" alt="Circl3DS v4.2.0 QR" src="qr/circl3ds_v4.2.png" />

  <p><i>Requires an active Wi-Fi connection and Custom Firmware (Luma3DS). Includes built-in auto-updater in the main menu.</i></p>
</div>

---

## ✨ Key Features

### 🎮 The 4 Rhythm Game Modes
1. **Standard (Circles):**
   - **Direct Touch Mode:** Tap circles, trace sliders, and spin spinners directly on the touchscreen with the stylus.
   - **Virtual Tablet Mode:** Look at the top screen while using the touchscreen as an active digitizer tablet.
   - GPU-rendered curved Bézier sliders, smooth snaking sliders, precise approach circles, and spinners.
2. **Taiko (Drums):**
   - Dynamic note stream featuring Don (red), Katsu (blue), Drumrolls (yellow), and Denden spinners.
   - Animated mascot that dances in sync with the song's BPM.
   - 4-zone interactive drum on the touchscreen alongside full physical button support (D-Pad, ABXY, L/R bumpers).
   - Switchable background between the animated Japanese festival scene and the beatmap's original background/video.
3. **Catch (Fruit Catch):**
   - Catch fruits, droplets, and bananas using the catcher and plate.
   - Visual **Hyperdash** effect with red streaks and speed acceleration.
   - Analog Circle Pad, D-Pad, or touch button controls.
4. **Mania (Piano/Keys):**
   - 4K column mode (auto-converting beatmaps to 4 columns) with column lighting and hit burst effects.
   - Hold notes rendered with `citro2d` primitives and stereoscopic 3D parallax.
   - On-the-fly **Scroll Speed adjustment** via `ZL`/`ZR`, Circle Pad Up/Down, `SELECT` + D-Pad Up/Down, or touch `-`/`+` buttons.

---

### 👓 Real Stereoscopic 3D Effect
- Take advantage of the **3D Depth Slider** on the top screen of the Nintendo 3DS.
- **Dynamic Layered Depth:** Hit objects travel from the depths of the 3D playfield toward the player, while judgement popups (`300`, `100`, `50`, `Miss`) float in front of the screen.

### 🎬 Background Video Playback
- Smooth background video playback optimized for 3DS hardware, synchronized to the millisecond with the audio track.
- Includes the `convert_videos_3ds.ps1` helper script to encode videos.

### ⌨️ QWERTY Touch Keyboard & Live Filtering
- Interactive touch search keyboard on the bottom screen that filters your song library **in real-time as you type** with the stylus.
- **Quick filter chips:** Filter instantly by mode (`[STD]`, `[TAIKO]`, `[CATCH]`, `[MANIA]`), minimum difficulty (`[*4+]`, `[*5+]`), or reset with `[ALL]`.

### ⚡ 15 Gameplay Modifiers (Mods)
- **Difficulty & Speed:** Easy (EZ), NoFail (NF), HalfTime (0.75x HT), HardRock (HR), SuddenDeath (SD), Perfect (PF), DoubleTime (1.5x DT), Nightcore (NC).
- **Visuals & Assistance:** Hidden (HD), Flashlight (FL), Relax (RX), AutoPilot (AP), SpunOut (SO), Mirror (MR), and Autoplay (AT).

### 📊 Local Records & Performance Points (PP)
- Real-time **PP (Performance Points)** calculation based on star difficulty, accuracy, and mods.
- Automatic local high score persistence on the SD card per song and mode.
- Results screen with detailed judgement breakdown, max combo, strain graphs, and grades (SS, S, A, B, C, D, F).

### 📡 Integrated Wi-Fi Song Transfer
- Built-in HTTP server (opened from the main menu) to upload `.osz` packages or folders from your PC/smartphone browser without removing your SD card, plus direct in-console 3DS downloads.

---

## 📥 Installation

### Requirements
- A Nintendo 3DS / 2DS console with Custom Firmware (Luma3DS).
- SD card with free space for songs.

### Installation Methods:
1. **CIA Format (Recommended):**
   - Copy `circl3ds.cia` to your SD card and install it with **FBI**.
   - It will appear directly on your HOME Menu with its custom icon and musical banner.
2. **3DSX Format (Homebrew Launcher):**
   - Copy `circl3ds.3dsx` and `circl3ds.smdh` to `sdmc:/3ds/circl3ds/`.
   - Launch it from the **Homebrew Launcher**.

---

## 🎵 Adding Songs (Beatmaps)

Place your songs in `.osz` format or as extracted folders in any of these SD paths:
- `sdmc:/3ds/circl3ds/songs/`
- `sdmc:/circl3ds/songs/` *(legacy paths like `sdmc:/3ds/osu-3ds/songs/` remain supported for backward compatibility)*

> **Note:** Upon launch, any `.osz` files placed in these directories are automatically extracted and indexed. You can also open **Downloads / Wi-Fi** from the **main menu** to upload maps via web browser or use **Direct 3DS Download** (`[Y]`).

---

## 🕹️ Controls

| Button | Action |
| :--- | :--- |
| **Stylus / Touchscreen** | Hit circles/sliders, navigate menus, use search keyboard and `MODS`/`SORT` buttons |
| **A / Touch** | Select song / Start gameplay |
| **B** | Back / Close search |
| **D-Pad Up / Down** | Browse song list |
| **D-Pad Left / Right** | Switch difficulty |
| **SELECT** | Toggle Local Records / Replays (Main Menu: Profile & StreetPass) |
| **START** | Cycle game mode in Song Select (Main Menu: Exit) |
| **X** | Toggle Top 5 Local Records panel (Main Menu: Auto-Updater) |
| **Y** | Hide/Show song info overlay (Main Menu: Profile & StreetPass) |
| **ZL / ZR** | Open search keyboard (Mania: adjust Scroll Speed) |

---

## 🛠️ Building from Source

Requires **devkitARM** and **libctru**.

```bash
# Clone the repository
git clone https://github.com/Acira345/Circl3DS.git
cd Circl3DS

# Build binaries (.3dsx, .elf, .cia)
make -j4
```

---

## ⚖️ Disclaimer & Credits
- **Circl3DS** is an independent project licensed under the **[MIT License](LICENSE)** (applies to source code; bundled sample media in `romfs/` remain property of their respective owners). It is not affiliated with, endorsed by, or connected to ppy Pty Ltd or Dean Herbert.
- Compatible with open community beatmap formats (`.osz` / `.osu`).
- Third-party libraries and license notices: see [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md) (*devkitPro*, *libctru*, *Citro2D*, *Citro3D*, *bannertool*, *makerom*).
