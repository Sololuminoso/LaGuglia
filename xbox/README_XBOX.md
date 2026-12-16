# La Guglia d'Eclissi — Xbox Edition

Questa cartella contiene la **Xbox Edition** completa del gioco, progettata per girare su **console Xbox One / Xbox Series X|S** e su **PC con Controller Xbox**, **senza alterare nessun file della versione originale** in `../src/`.

---

## Controlli Controller Xbox

| Tasto Xbox | Funzione in Combattimento | Funzione nei Menu / Mappa |
|---|---|---|
| **D-Pad / Levetta Sx** | Scorre le carte in mano | Scorre archetipi, nodi mappa, oggetti e carte |
| **`(A)`** | Gioca la carta selezionata | Conferma / Entra nel nodo / Acquista / Forgia |
| **`(B)`** | Apre la cintura delle Pozioni | Indietro / Chiudi finestra / Salta ricompensa |
| **`(X)`** | Apre la **Scheda Dettagliata** della carta | Vedi Mazzo Iniziale / Ispeziona carta |
| **`(Y)`** | **Termina il Turno** | Pozioni (sulla Mappa) / Audio ON-OFF (nel Menu) |
| **`LB` / `RB`** | Cambia nemico bersaglio | Cambia pila nel visualizzatore (*Mazzo / Pesca / Scarti*) |
| **`VIEW` (Back)** | Apre il visualizzatore Mazzo / Pile | Apre il tuo Mazzo completo |
| **`MENU` (Start)** | Attiva/disattiva Audio | Schermo intero (nel Menu) / Audio ON-OFF |

Include inoltre il supporto alla **vibrazione (Rumble)** del controller Xbox su colpi pesanti, danni subiti, forgiatura, apertura dei forzieri e ruggito dei Boss.

---

## Tre Modi per Giocarci

### 1. Subito su PC con Pad Xbox (XInput nativo)
Dalla cartella `xbox\` esegui:
```bat
build_xbox_pc.bat run
```
Genera `xbox\build\LaGuglia_XboxEdition.exe` (premi `F11` o `MENU` nel titolo per andare a schermo intero sulla TV/monitor).

---

### 2. App Nativa su Console Xbox One / Xbox Series X|S (Xbox Dev Mode — UWP)
Il progetto in `xbox/uwp/` usa **Direct3D 11** (upscaling pixel-art nitido in 1080p/4K senza bordi overscan TV), **XAudio2** e **`Windows.Gaming.Input`**.

#### Come installarlo sulla tua Xbox:
1. **Scarica il pacchetto `.msix` già compilato e firmato**:
   - Vai nella sezione **Releases** di `https://github.com/Sololuminoso/LaGuglia/releases` e scarica direttamente il file **`LaGuglia_Xbox_x64_v1.0.1.msix`** (non un file `.zip`: Xbox Device Portal accetta esclusivamente pacchetti `.msix`!).
   - *(Oppure, per generarlo in locale su un PC con Visual Studio C++ + Windows SDK, esegui `powershell -ExecutionPolicy Bypass -File xbox\uwp\build_msix.ps1`)*.
2. **Carica il file `.msix` sulla Xbox**:
   - Attiva la **Xbox Developer Mode** sulla console e annota l'indirizzo di **Xbox Device Portal** mostrato a schermo (es. `https://192.168.1.50:11443`).
   - Dal browser del PC apri quell'indirizzo, vai in **My games & apps → Add**, seleziona **`LaGuglia_Xbox_x64_v1.0.1.msix`**, clicca **Next** (non serve caricare nessuna dipendenza aggiuntiva) e premi **Start**.
   - Avvia **La Guglia d'Eclissi** direttamente dalla Home di Xbox Dev Mode col tuo pad!

---

### 3. Via Browser Microsoft Edge su Xbox (WebAssembly + SDL2, senza Dev Mode)
1. Scarica l'artifact **`LaGuglia-Xbox-Edge-Web`** da GitHub Actions (oppure compila `xbox/web/build_web_xbox.sh` con Emscripten) e pubblicalo su GitHub Pages / server locale.
2. Apri il link da **Microsoft Edge sulla tua Xbox**, tieni premuto il tasto **Menu** del pad e seleziona **Usa controlli di gioco**, poi clicca **Schermo Intero**.
