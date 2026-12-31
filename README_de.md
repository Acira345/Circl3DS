[Español](README.md) · [English](README_en.md) · [Polski](README_pl.md) · [Русский](README_ru.md) · **Deutsch**

# Circl3DS 🌸

**Circl3DS** ist ein unabhängiges Rhythmusspiel und Engine für die **Nintendo 3DS, 2DS, New 3DS und New 2DS**-Konsolenfamilie. Es wurde von Grund auf in C++11 unter Verwendung von `libctru`, `Citro2D` und `Citro3D` entwickelt und unterstützt Community-Beatmaps im `.osz`- und `.osu`-Format.

Das Spiel ist hochgradig optimiert, um selbst auf dem ursprünglichen Konsolenmodell (Old 3DS) mit **stabilen 60 FPS** zu laufen. Es nutzt dabei das Dual-Screen-Konzept, den Touch-Stylus sowie den **echten stereoskopischen 3D-Effekt** voll aus.

---

### 📲 Schnelle Installation (.CIA) — v4.1.0

Scanne den untenstehenden QR-Code mit der Anwendung **FBI** auf deiner Konsole (`Remote Install` ➔ `Scan QR Code`), um `circl3ds.cia` direkt über WLAN herunterzuladen und zu installieren, oder lade `.cia` / `.3dsx` unter [Releases v4.1.0](https://github.com/Acira345/Circl3DS/releases/tag/4.1) herunter:

<div align="center">
  <img width="400" height="400" alt="Circl3DS v4.1.0 QR" src="qr/circl3ds_v4.1.png" />

  <p><i>Erfordert eine aktive WLAN-Verbindung sowie eine Custom Firmware (Luma3DS). Enthält einen integrierten Auto-Updater im Hauptmenü.</i></p>
</div>

---

## ✨ Hauptmerkmale

### 🎮 Die 4 Rhythmus-Spielmodi
1. **Standard (Circles):**
   - **Direct-Touch-Modus:** Tippe mit dem Stylus direkt auf dem unteren Bildschirm auf Kreise, Slider und Spinner.
   - **Virtueller Tablet-Modus:** Spiele, indem du den oberen Bildschirm beobachtest, während du den Touchscreen als virtuelles Grafiktablett nutzt.
   - GPU-gerenderte, auf Bézier-Kurven basierende Slider, schlangenartige Animationen (*Snake-Slider*), präzise Approach-Circles und Spinner.
2. **Taiko (Drums):**
   - Dynamische Notenbahn mit Don (rot), Katsu (blau), Trommelwirbeln (gelb) und Denden (riesige Spinner).
   - Animiertes Maskottchen, das im Takt des BPM des Songs springt.
   - Interaktives, in vier Zonen unterteiltes Touch-Trommelfeld auf dem unteren Bildschirm; vollständige Unterstützung für physische Bedienelemente (Steuerkreuz, ABXY-Tasten sowie L/R-Schultertasten).
   - Umschaltbarer Hintergrund zwischen dem animierten japanischen Fest-Szenario und dem ursprünglichen Hintergrund oder Video der Beatmap.
3. **Catch (Fruit Catch):**
   - Fange Früchte, kleine Tropfen (*Droplets*) und Bananen mit dem Fänger und Teller.
   - **Hyperdash**-Effekt mit Lichtblitzen und einer roten Spur bei extremer Beschleunigung.
   - Steuerung über das analoge Schiebepad, das Steuerkreuz oder per Touch-Tasten.
4. **Mania (Piano/Keys):**
   - 4K-Modus (mit automatischer Konvertierung von Beatmaps auf 4 Spalten) mit beleuchteten Spalten und Partikeleffekten beim Treffen jeder Note.
   - Gehaltene Noten (*Hold Notes*), gezeichnet mit `citro2d` und stereoskopischer 3D-Parallaxe.
   - **Anpassung der Scroll-Geschwindigkeit** während des Spiels über `ZL`/`ZR`, Schiebepad oben/unten, `SELECT` + Steuerkreuz oben/unten oder die Touch-Tasten `-`/`+`.

---

### 👓 Echter stereoskopischer 3D-Effekt
- Nutzt den **3D-Regler** des Nintendo 3DS für den oberen Bildschirm.
- **Dynamische Ebenentiefe:** Noten bewegen sich aus der Tiefe des 3D-Tunnels auf den Spieler zu, während die Wertungen (`300`, `100`, `50`, `Miss`) aus dem Bildschirm herausragen.

### 🎬 Unterstützung für Hintergrundvideos
- Flüssige Wiedergabe von Musikvideos in einem für den 3DS optimierten Format, millisekundengenau mit der Audiospur synchronisiert.
- Enthält das Skript `convert_videos_3ds.ps1` zur Video-Optimierung.

### ⌨️ QWERTY-Touch-Tastatur und Echtzeit-Filter
- Interaktive Suche auf dem unteren Bildschirm, die deine Musikbibliothek **in Echtzeit während der Eingabe** mit dem Stylus filtert.
- **Schnellfilter-Chips:** Filtere sofort nach Spielmodus (`[STD]`, `[TAIKO]`, `[CATCH]`, `[MANIA]`), Mindestschwierigkeit (`[*4+]`, `[*5+]`) oder setze die Ansicht mit `[ALLE]` zurück.

### ⚡ 15 Gameplay-Modifikatoren (Mods)
- **Schwierigkeit und Geschwindigkeit:** Easy (EZ), NoFail (NF), HalfTime (0.75x HT), HardRock (HR), SuddenDeath (SD), Perfect (PF), DoubleTime (1.5x DT), Nightcore (NC).
- **Visualisierung und Hilfen:** Hidden (HD), Flashlight (FL), Relax (RX), AutoPilot (AP), SpunOut (SO), Mirror (MR) und Autoplay (AT).

### 📊 Lokale Rekorde und PP-System
- Echtzeit-Berechnung von **PP (Performance Points)** basierend auf Sternebewertung, Genauigkeit und aktiven Mods.
- Automatische Speicherung lokaler Rekorde auf der SD-Karte – getrennt nach Song und Spielmodus.
- Detaillierter Ergebnisbildschirm mit Aufschlüsselung der Treffer, maximaler Combo, Belastungsdiagramm (*Strain Graph*) und Bewertung (SS, S, A, B, C, D, F).

### 📡 WLAN-Server und kabellose Übertragung
- Integrierter Webserver (über das Hauptmenü erreichbar): Übertrage `.osz`-Beatmaps oder entpackte Ordner direkt über den Browser deines PCs oder Smartphones – plus direkte Downloads auf dem 3DS.

---

## 📥 Installation

### Voraussetzungen
- Eine Konsole der Nintendo 3DS / 2DS-Familie mit Custom Firmware (Luma3DS).
- Eine SD-Karte mit ausreichend Speicherplatz für Songs.

### Installationsmethoden:
1. **CIA-Format (Empfohlen):**
   - Kopiere `circl3ds.cia` auf deine SD-Karte und installiere die Datei mit **FBI**.
   - Die Anwendung erscheint direkt im HOME-Menü deiner Konsole mit eigenem Symbol und musikalischem Banner.
2. **3DSX-Format (Homebrew Launcher):**
   - Kopiere `circl3ds.3dsx` und `circl3ds.smdh` in den Ordner `sdmc:/3ds/circl3ds/`.
   - Starte sie über den **Homebrew Launcher**.

---

## 🎵 Songs (Beatmaps) hinzufügen

Du kannst deine Songs im `.osz`-Format oder als entpackte Ordner in einem der folgenden Verzeichnisse auf deiner SD-Karte ablegen:
- `sdmc:/3ds/circl3ds/songs/`
- `sdmc:/circl3ds/songs/` *(ältere Pfade wie `sdmc:/3ds/osu-3ds/songs/` werden aus Kompatibilitätsgründen weiterhin unterstützt)*

> **Hinweis:** Beim Starten des Spiels werden alle `.osz`-Dateien in diesen Ordnern automatisch entpackt und indexiert. Alternativ kannst du im **Hauptmenü** den Bereich **Downloads / Wi-Fi** öffnen, um Karten per Webbrowser hochzuladen oder den **Direkten 3DS-Download** (`[Y]`) zu nutzen.

---

## 🕹️ Grundlegende Steuerung

| Taste | Aktion |
| :--- | :--- |
| **Stylus / Touchscreen** | Kreise/Slider antippen, Suchtastatur bedienen, Menüs sowie `MODS`/`SORT`-Schaltflächen nutzen |
| **A / Touchscreen** | Song auswählen / Spiel starten |
| **B** | Zum vorherigen Menü zurückkehren / Suchleiste schließen |
| **Steuerkreuz (oben/unten)** | Durch die Songliste navigieren |
| **Steuerkreuz (links/rechts)** | Schwierigkeitsgrad der Map ändern |
| **SELECT** | Lokale Rekorde / Replays umschalten (Hauptmenü: Profil & StreetPass) |
| **START** | Spielmodus in der Songauswahl wechseln (Hauptmenü: Beenden) |
| **X** | Top-5-Rekorde-Panel ein-/ausblenden (Hauptmenü: Auto-Updater) |
| **Y** | Song-Infos ein-/ausblenden (Hauptmenü: Profil & StreetPass) |
| **ZL / ZR** | Suchtastatur öffnen (Mania: Scroll-Geschwindigkeit anpassen) |

---

## 🛠️ Kompilieren aus dem Quellcode

Das Projekt verwendet **devkitARM** und **libctru**.

```bash
# Repository klonen
git clone https://github.com/Acira345/Circl3DS.git
cd Circl3DS

# Binärdateien kompilieren (.3dsx, .elf, .cia)
make -j4
```

---

## ⚖️ Haftungsausschluss & Danksagungen
- **Circl3DS** ist ein unabhängiges Projekt unter der **[MIT-Lizenz](LICENSE)** (gilt für den Quellcode; enthaltene Beispielmedien in `romfs/` bleiben Eigentum der jeweiligen Urheber). Es ist nicht mit ppy Pty Ltd oder Dean Herbert verbunden.
- Kompatibel mit den offenen Community-Beatmap-Formaten `.osz` / `.osu`.
- Bibliotheken und Lizenzen von Drittanbietern: siehe [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md) (*devkitPro*, *libctru*, *Citro2D*, *Citro3D*, *bannertool*, *makerom*).
