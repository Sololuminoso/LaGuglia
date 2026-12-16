# La Guglia

Un roguelike deckbuilder 2D in **C++** (zero dipendenze esterne: motore grafico software 2D Win32 GDI `640x400` + sintetizzatore audio chiptune WinMM in tempo reale), interamente in italiano.

## Caratteristiche Principali
- **3 Archetipi Originali** con meccaniche e ritratti dedicati:
  1. **Torin, Fabbro delle Braci** (`82 PV` | *Incudine Portatile*): accumula **Calore**, forgia difese incandescenti e potenzia i colpi roventi.
  2. **Lyra, Tessitrice del Tempo** (`72 PV` | *Pendolo Spezzato*): manipola **Eco Temporale** (sconti di energia), **Gelo** e controllo del mazzo.
  3. **Vesper, Cavaliere Lunare** (`76 PV` | *Talismano dell'Eclissi*): alterna **Luna Crescente** (scudo e guarigione) e **Luna Rossa** (danni amplificati e rubavita).
- **Campagna su 3 Atti (30 Piani totali)** con mappa ramificata a nodi in stile *Slay the Spire*:
  - **Atto I**: *Catacombe di Cenere*
  - **Atto II**: *Città Sospesa di Vetro*
  - **Atto III**: *L'Orologio dell'Architetto*
- **Stanze, Tesori e Personaggi Ricorrenti**: combattimenti normali, Miniboss, Boss di fine atto, **Stanze del Tesoro / Artefatti** dopo Miniboss e Boss, Falò (riposo o forgiatura `+`), Mercante (*Vespera*) ed eventi narrativi con personaggi ricorrenti in ritratti pixel-art stile *Stardew Valley*.
- **UI Dettagliata & Card Inspector**: carte illustrate, icone stato con tooltip esplicativi e finestra di ispezione dettagliata delle carte (con lore, glossario delle parole chiave e anteprima del potenziamento `+`).
- **Audio Chiptune & Effetti Sonori**: colonne sonore procedurali dedicate per menu, mappe dei 3 atti, combattimenti, boss e falò + effetti sonori retro (disattivabili in ogni momento con `[M]` o dal pulsante audio).

## Compilazione ed Esecuzione (Windows)

Compila ed esegui in un solo comando:
```bat
build.bat run
```

Oppure compila soltanto:
```bat
build.bat
build\LaGuglia2D.exe
```

Con `make` (MinGW / MSYS2):
```bash
make
```

## Struttura del Progetto
- `src/types.hpp` — Strutture dati di classi, carte, reliquie/artefatti, pozioni, nemici, nodi mappa ed eventi.
- `src/engine2d.hpp` / `src/engine2d.cpp` — Motore 2D software `640x400` su Win32 GDI (input mouse/tastiera, primitive grafiche, font bitmap UTF-8 italiano).
- `src/audio.hpp` / `src/audio.cpp` — Sintetizzatore chiptune multicanale ed effetti sonori via WinMM (`waveOut`).
- `src/sprites.hpp` / `src/sprites.cpp` — Ritratti `32x32`, sprite eroi e nemici, sfondi multipli, icone mappa/stati e illustrazioni carte.
- `src/data.hpp` / `src/data.cpp` — Catalogo di oltre 36 carte (con versioni `+`), reliquie, pozioni, oltre 14 nemici/boss e testi della storia.
- `src/map2d.hpp` / `src/map2d.cpp` — Generatore procedurale delle mappe ramificate a 10 piani per ciascun atto.
- `src/game2d.hpp` / `src/game2d.cpp` — Loop di gioco, UI, combattimento, Card Inspector, eventi, mercante, falò e stanze del tesoro.
- `src/main.cpp` — Entry point.
