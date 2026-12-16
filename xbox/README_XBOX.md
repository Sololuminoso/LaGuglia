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
1. **Ottieni il pacchetto `.appx` / `.msix` UWP `x64`**:
   - **Automaticamente da GitHub (senza installare Visual Studio):** apri la scheda **Actions** del repository `Sololuminoso/LaGuglia` su GitHub e scarica l'artifact **`LaGuglia-Xbox-UWP-x64`**.
   - **Oppure compilando in locale con Visual Studio 2022** (con componente *Sviluppo di app per la piattaforma UWP in C++*):
     ```powershell
     cmake -S xbox/uwp -B xbox/uwp/build -G "Visual Studio 17 2022" -A x64 -DCMAKE_SYSTEM_NAME=WindowsStore -DCMAKE_SYSTEM_VERSION=10.0
     cmake --build xbox/uwp/build --config Release -- /p:UapAppxPackageBuildMode=SideloadOnly /p:AppxBundle=Never
     ```
2. **Carica il gioco sulla Xbox**:
   - Attiva la **Xbox Developer Mode** sulla console e annota l'indirizzo di **Xbox Device Portal** mostrato a schermo (es. `https://192.168.1.50:11443`).
   - Dal browser del PC apri quell'indirizzo, vai in **My games & apps → Add**, seleziona il file `.appx`/`.msix` (e l'eventuale certificato `.cer` nella cartella `AppPackages`) e clicca **Start**.
   - Avvia **La Guglia d'Eclissi** direttamente dalla Home di Xbox Dev Mode col tuo pad!

---

### 3. Via Browser Microsoft Edge su Xbox (WebAssembly + SDL2, senza Dev Mode)
1. Scarica l'artifact **`LaGuglia-Xbox-Edge-Web`** da GitHub Actions (oppure compila `xbox/web/build_web_xbox.sh` con Emscripten) e pubblicalo su GitHub Pages / server locale.
2. Apri il link da **Microsoft Edge sulla tua Xbox**, tieni premuto il tasto **Menu** del pad e seleziona **Usa controlli di gioco**, poi clicca **Schermo Intero**.
