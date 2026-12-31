[Español](README.md) · [English](README_en.md) · **Polski** · [Русский](README_ru.md) · [Deutsch](README_de.md)

# Circl3DS 🌸

**Circl3DS** to niezależna gra i silnik rytmiczny na konsole z rodziny **Nintendo 3DS, 2DS, New 3DS oraz New 2DS**. Projekt został napisany od podstaw w języku C++11 z wykorzystaniem bibliotek `libctru`, `Citro2D` oraz `Citro3D`, z pełną kompatybilnością z mapami społeczności w formacie `.osz` i `.osu`.

Gra jest wysoce zoptymalizowana, dzięki czemu osiąga **stabilne 60 FPS** nawet na podstawowym modelu konsoli (Old 3DS). W pełni wykorzystuje ona układ dwóch ekranów, obsługę za pomocą rysika na ekranie dotykowym oraz **prawdziwe stereoskopowe efekty 3D**.

---

### 📲 Szybka instalacja (.CIA) — v4.1.0

Zeskanuj poniższy kod QR za pomocą aplikacji **FBI** na swojej konsoli (`Remote Install` ➔ `Scan QR Code`), aby pobrać i zainstalować plik `circl3ds.cia` bezpośrednio przez sieć Wi-Fi, lub pobierz `.cia` / `.3dsx` z [Releases v4.1.0](https://github.com/Acira345/Circl3DS/releases/tag/4.1):

<div align="center">
  <img width="400" height="400" alt="Circl3DS v4.1.0 QR" src="qr/circl3ds_v4.1.png" />

  <p><i>Wymaga aktywnego połączenia z siecią Wi-Fi oraz Custom Firmware (Luma3DS). Zawiera wbudowany auto-aktualizator w menu głównym.</i></p>
</div>

---

## ✨ Główne funkcje

### 🎮 4 tryby gry rytmicznej
1. **Standard (Circles):**
   - **Tryb bezpośredniego dotyku:** Dotykaj kółek, sliderów i spinnerów rysikiem bezpośrednio na dolnym ekranie.
   - **Tryb wirtualnego tabletu:** Patrz na górny ekran, używając dolnego ekranu dotykowego jako tabletu graficznego.
   - Krzywe Béziera renderowane na GPU, płynne animacje (*snake sliders*), precyzyjne approach circles i spinnery.
2. **Taiko (Drums):**
   - Dynamiczna ścieżka nut z Don (czerwone), Katsu (niebieskie), Drumrolls (żółte) i Denden (duże spinnery).
   - Animowana maskotka tańcząca w rytm BPM utworu.
   - Interaktywny 4-strefowy bęben dotykowy na dolnym ekranie oraz pełna obsługa przycisków fizycznych (Krzyżak, ABXY, spusty L/R).
   - Przełączane tło między animowanym japońskim festiwalem a oryginalnym obrazem lub wideo beatmapy.
3. **Catch (Fruit Catch):**
   - Łap owoce, kropelki (*droplets*) i banany za pomocą łapacza i talerza.
   - Efekt wizualny **Hyperdash** z czerwonym śladem przy gwałtownym przyspieszeniu.
   - Sterowanie analogowym Circle Padem, Krzyżakiem lub przyciskami dotykowymi.
4. **Mania (Piano/Keys):**
   - Tryb 4K (z automatyczną konwersją beatmap do 4 kolumn), podświetleniem kolumn i efektami cząsteczkowymi przy trafieniu.
   - Nuty przytrzymywane (*hold notes*) rysowane za pomocą `citro2d` z paralaksą stereoskopową 3D.
   - Regulacja **prędkości przewijania (Scroll Speed)** w locie za pomocą `ZL`/`ZR`, Circle Pad góra/dół, `SELECT` + Krzyżak góra/dół lub dotykowych przycisków `-`/`+`.

---

### 👓 Prawdziwy efekt stereoskopowy 3D
- Wykorzystuje **suwak 3D** na górnym ekranie konsoli Nintendo 3DS.
- **Dynamiczna głębia warstw:** Nuty zbliżają się z głębi tunelu 3D, a oceny trafień (`300`, `100`, `50`, `Miss`) unoszą się ponad ekranem.

### 🎬 Obsługa wideo w tle
- Płynne odtwarzanie teledysków zoptymalizowanych pod kątem 3DS, zsynchronizowanych co do milisekundy ze ścieżką dźwiękową.
- Zawiera skrypt `convert_videos_3ds.ps1` do konwersji filmów.

### ⌨️ Klawiatura dotykowa QWERTY i filtry na żywo
- Interaktywna wyszukiwarka na dolnym ekranie, która filtruje bibliotekę piosenek **w czasie rzeczywistym podczas pisania** rysikiem.
- **Szybkie filtry:** Filtruj natychmiast według trybu (`[STD]`, `[TAIKO]`, `[CATCH]`, `[MANIA]`), minimalnej trudności (`[*4+]`, `[*5+]`) lub zresetuj przyciskiem `[WSZYSTKIE]`.

### ⚡ 15 modyfikatorów rozgrywki (Mods)
- **Trudność i prędkość:** Easy (EZ), NoFail (NF), HalfTime (0.75x HT), HardRock (HR), SuddenDeath (SD), Perfect (PF), DoubleTime (1.5x DT), Nightcore (NC).
- **Wizualne i wspomaganie:** Hidden (HD), Flashlight (FL), Relax (RX), AutoPilot (AP), SpunOut (SO), Mirror (MR) oraz Autoplay (AT).

### 📊 Lokalne rekordy i system PP
- Obliczanie punktów **PP (Performance Points)** w czasie rzeczywistym na podstawie gwiazdek, dokładności i modów.
- Automatyczny zapis lokalnych rekordów na karcie SD dla każdej piosenki i trybu.
- Szczegółowy ekran wyników z podziałem trafień, maksymalnym combo, wykresem trudności (*strain graph*) i oceną (SS, S, A, B, C, D, F).

### 📡 Serwer Wi-Fi i przesyłanie bezprzewodowe
- Wbudowany serwer HTTP (uruchamiany z menu głównego): przesyłaj paczki `.osz` lub foldery prosto z przeglądarki komputera lub smartfona bez wyjmowania karty SD, a także korzystaj z pobierania bezpośredniego na 3DS.

---

## 📥 Instalacja

### Wymagania
- Konsola z rodziny Nintendo 3DS / 2DS z Custom Firmware (Luma3DS).
- Karta SD z wolnym miejscem na piosenki.

### Metody instalacji:
1. **Format CIA (Zalecany):**
   - Skopiuj `circl3ds.cia` na kartę SD i zainstaluj aplikacją **FBI**.
   - Gra pojawi się bezpośrednio w Menu HOME z własną ikoną i banerem muzycznym.
2. **Format 3DSX (Homebrew Launcher):**
   - Skopiuj `circl3ds.3dsx` oraz `circl3ds.smdh` do folderu `sdmc:/3ds/circl3ds/`.
   - Uruchom przez **Homebrew Launcher**.

---

## 🎵 Jak dodać piosenki (Beatmapy)

Umieść piosenki w formacie `.osz` lub jako rozpakowane foldery w jednej z poniższych ścieżek na karcie SD:
- `sdmc:/3ds/circl3ds/songs/`
- `sdmc:/circl3ds/songs/` *(starsze ścieżki jak `sdmc:/3ds/osu-3ds/songs/` są nadal obsługiwane dla zgodności wstecznej)*

> **Uwaga:** Przy uruchomieniu gry wszystkie pliki `.osz` umieszczone w tych folderach zostaną automatycznie wypakowane i zaindeksowane. Możesz również otworzyć **Pobieranie / Wi-Fi** w **menu głównym**, aby wysyłać mapy z przeglądarki lub użyć **Bezpośredniego pobierania na 3DS** (`[Y]`).

---

## 🕹️ Podstawowe sterowanie

| Przycisk | Akcja |
| :--- | :--- |
| **Rysik / Ekran dotykowy** | Trafianie kółek/sliderów, obsługa klawiatury, nawigacja oraz przyciski `MODS`/`SORTUJ` |
| **A / Dotyk** | Wybór piosenki / Start rozgrywki |
| **B** | Powrót / Zamknięcie wyszukiwarki |
| **Krzyżak góra / dół** | Przewijanie listy piosenek |
| **Krzyżak lewo / prawo** | Zmiana poziomu trudności |
| **SELECT** | Przełączanie rekordów lokalnych / powtórek (Menu główne: Profil i StreetPass) |
| **START** | Zmiana trybu gry na liście piosenek (Menu główne: Wyjście) |
| **X** | Pokaż/ukryj panel Top 5 rekordów (Menu główne: Auto-aktualizator) |
| **Y** | Pokaż/ukryj informacje o utworze (Menu główne: Profil i StreetPass) |
| **ZL / ZR** | Otwarcie klawiatury wyszukiwania (Mania: regulacja Scroll Speed) |

---

## 🛠️ Kompilacja ze źródeł

Wymagane narzędzia: **devkitARM** i **libctru**.

```bash
# Klonowanie repozytorium
git clone https://github.com/Acira345/Circl3DS.git
cd Circl3DS

# Kompilacja plików binarnych (.3dsx, .elf, .cia)
make -j4
```

---

## ⚖️ Zastrzeżenie prawne i podziękowania
- **Circl3DS** jest niezależnym projektem na **[licencji MIT](LICENSE)** (dotyczy kodu źródłowego; przykładowe pliki multimedialne w `romfs/` należą do ich prawnych właścicieli). Nie jest powiązany ani wspierany przez ppy Pty Ltd ani Deana Herberta.
- Kompatybilny z otwartymi formatami beatmap `.osz` / `.osu`.
- Biblioteki i licencje firm trzecich: zobacz [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md) (*devkitPro*, *libctru*, *Citro2D*, *Citro3D*, *bannertool*, *makerom*).
