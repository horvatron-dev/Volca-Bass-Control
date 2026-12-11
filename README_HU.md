# Volca Bass Control – fejlesztői projekt

JUCE 8.0.6 / C++17 projekt, amely két külön terméket fordít Windows 10/11 x64 rendszeren:
- VST3 MIDI effekt Ableton Live 11-hez.
- Külön natív Standalone Windows alkalmazás, közvetlen MIDI OUT eszközválasztással.

## Mit tartalmaz?

- 12 dokumentált Volca Bass MIDI CC paraméter (CC 5, 11, 40–49).
- MIDI csatorna választás.
- VST3: host PPQ/tempo alapján ütemezett MIDI Clock, Start/Stop és 16 lépéses Note On szekvenszer.
- VST3: lépésenkénti hangmagasság-állítás és mentés a plugin állapotába.
- Standalone: közvetlen MIDI OUT eszközválasztás, 12 CC vezérlő, csatornaválasztás, tempo és 16 lépéses Note On szekvenszer.
- Ableton automatizálható paraméterek (APVTS).
- Plugin állapot/preset-adatok mentése a DAW projektállapotába.
- Volca Bass ihlette sárga-narancs / grafit kezelőfelület.
- JUCE VST3 és Standalone build target.

## Fordítás Windows 10/11 alatt

Szükséges:
- Visual Studio 2022 (Desktop development with C++)
- CMake 3.22 vagy újabb
- Git
- Internetkapcsolat az első konfiguráláskor (a CMake letölti a JUCE 8.0.6 forrást)

A projekt könyvtárában PowerShellből:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

A VST3 a `build/VolcaBassControl_artefacts/Release/` könyvtárba kerül. A külön Standalone EXE a `build/VolcaBassControlStandalone_artefacts/Release/` könyvtárban található. A pontos útvonalakat a CMake build kimenete is jelzi.

## Ableton Live 11

1. Telepítsd a VST3-at a VST3 könyvtárba (általában `C:\Program Files\Common Files\VST3`).
2. Live-ban engedélyezd a VST3 plugineket, majd végezz rescan-t.
3. A plugin MIDI kimenetét a Live MIDI routingján keresztül irányítsd a MIDISPORT 4x4 megfelelő OUT portjára.
4. A Volca Bass globális beállításában a MIDI RX ShortMessage legyen ON; külső clockhoz a MIDI Clock Src legyen AUTO.

## Fontos műszaki korlátok

- A tempo nem MIDI CC: a plugin host PPQ/transport alapján küld MIDI Clock impulzusokat.
- A saját sequencer MIDI Note On triggereket küld; nem szerkeszti a Volca belső patternjeit.
- A Volca Bass nem ad vissza teljes paraméter-visszajelzést, ezért a felület az utoljára a pluginből küldött értékeket mutatja.
- A VST3 szekvenszerben a lépések be/ki kapcsolhatók, és a kiválasztott lépés hangmagassága állítható.
- A külön Standalone alkalmazásban a 16 lépés ki/be kapcsolható, az aktuális hangmagasság közös a lépések között.
- A MIDI Clock és a sequencer host PPQ alapján működik. Valós eszközön és Ableton Live 11-ben tesztelni kell.
- A külön Standalone alkalmazás a JUCE MIDI OUT eszközlistájából választ portot, és közvetlenül küld üzeneteket a kiválasztott kimenetre.

## Állapot

Ez forráskódprojekt, nem aláírt telepítő és nem előre lefordított Windows EXE/VST3. A Windowsos build és a MIDISPORT 4x4 + Volca Bass hardverteszt még elvégzendő.


## v1.1 fejlesztések
- Külön Windows GUI alkalmazás saját MIDI OUT eszközválasztóval (nem a JUCE plugin-wrapper).
- MIDI Clock több impulzussal is kezeli az audio-blokkon belüli PPQ határokat.
- MIDI Start/Stop küldése a host transport állapotváltásakor.
- VST3 lépésenkénti hangmagasság-szerkesztő.
- A standalone sequencer a kiválasztott MIDI kimenetre küld MIDI Clock, Start/Stop, CC és Note On üzeneteket.

A standalone tempója helyi órajelből számol, ezért nem helyettesít egy professzionális, jittermentes MIDI clock generátort. A 2 ms-os GUI timer és a Windows ütemezése miatt a valós órajel pontosságát hardveren kell ellenőrizni. A VST3 host-PPQ ütemezése pontosabb alapot ad Ableton használatakor.

## Automatikus Windows build GitHub Actions segítségével

A `.github/workflows/build-windows.yml` munkafolyamat Windows Server 2022 környezetben fordítja le a Standalone és VST3 célokat. Töltsd fel ezt a projektkönyvtárat egy GitHub repository-ba (`main` vagy `master` ágra), majd a repository **Actions** lapján indítsd el a **Build Windows (x64)** workflow-t a **Run workflow** gombbal. Sikeres build után a `VolcaBassControl-Windows-x64` nevű artifactból letölthetők a lefordított fájlok.

A helyi fordításhoz továbbra is a `BUILD_WINDOWS.bat` futtatható Visual Studio 2022 Developer környezetben. Az első fordításkor a JUCE 8.0.6 letöltéséhez internetkapcsolat szükséges.
