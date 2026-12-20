# Stunts Redux

<p align="center">
  <img src="docs/images/sunset.png" width="840" alt="Stunts Redux, una sportiva rossa sulla strada al tramonto in pixel art VGA">
</p>

**Italiano · English | Linux x86-64 | Python + C++17 | [GPL-3.0-only](LICENSE)**

Come cambia una gara se, dopo un salto, la ruota anteriore sinistra comincia a perdere pressione? In Stunts Redux puoi seguire il danno dalla prima vibrazione alla perdita del copertone, osservare il cerchio che striscia sull’asfalto e decidere se spendere i crediti per una riparazione.

Redux è una reinterpretazione indipendente di **Stunts per MS-DOS**. Il gioco DOS gira localmente tramite DOSBox Pure. Redux legge lo stato della corsa, disegna nuove viste e aggiunge meteo, meccanica, avversari e progressione. La grafica parte da un quadro VGA di **320 × 200 pixel con 256 colori**.

[Anteprima](#anteprima) · [Installazione](#installazione) · [Comandi](#comandi) · [Codice e ricerca](#codice-e-ricerca) · [English quick start](#english-quick-start)

## Anteprima

Puoi esplorare il tramonto, il temporale e una selezione di distintivi senza installare il gioco originale. Servono Python 3 con ambiente virtuale e un display grafico. La configurazione provata usa Python 3.13 e Pygame 2.6.1.

```bash
git clone https://github.com/Indr1d-C0ld/Stunts-Redux.git
cd Stunts-Redux
python3 -m venv .venv
source .venv/bin/activate
python3 -m pip install -r requirements.txt
python3 preview.py --it
```

Usa **← →** per cambiare scena, **Tab** per la lingua ed **Esc** per uscire. Questa anteprima animata mostra la grafica del progetto. Per guidare segui la procedura di installazione.

<p align="center">
  <img width="48%" src="docs/images/storm.png" alt="Pioggia sulla strada al tramonto">
  <img width="48%" src="docs/images/badges.png" alt="Esempi dei distintivi disegnati per i traguardi">
</p>

## In pista

- **Garage** — 11 vetture con 64 combinazioni di colori e livree per modello. La vista tecnica mostra sterzo, sospensioni e parti mobili. Cambia angolazione per osservare come ciascuna ruota segue il fondo.
- **Danni** — urti, atterraggi e fuorigiri hanno conseguenze diverse. Pressione, temperatura e usura degli pneumatici interagiscono con l’aderenza. Olio, detriti, fumo e scintille aiutano a individuare l’origine di un problema.
- **Meteo** — sereno, pioggia, nebbia, notte, temporale e tramonto dinamico. Sul bagnato contano velocità e traiettoria rispetto alle pozzanghere. Al buio puoi commutare gli abbaglianti.
- **Rivali** — sei piloti con profili distinti. Nei duelli dal vivo puoi attivare l’adattamento da Assetto con i danni abilitati. Questa opzione modifica temporaneamente un parametro di velocità del pilota DOS e può far divergere i replay. È disattivata all’avvio.
- **Traguardi** — 108 obiettivi in nove gruppi. Quando ne sblocchi uno, una notifica rivela il distintivo. La bacheca conserva i risultati tra le sessioni.

![Officina, modelli in movimento e vista tecnica durante le prove di guida](docs/images/workshop.png)

*Immagini di gioco dalla configurazione locale di sviluppo. Le tre scene dell’anteprima sono riproducibili dal solo repository.*

### Una stagione in tre tappe

La **Coppa GT** propone tre manche sulla pista DEFAULT con la Countach. Il **Tour** cambia le condizioni fra una prova e l’altra e confronta la tua guida con traiettorie registrate. Parti con 620 crediti, tre kit e un treno di gomme di scorta. Le spese di officina incidono sulle tappe successive.

| Tappa del Tour | Pista | Auto | Meteo |
| --- | --- | --- | --- |
| 1 | DEFAULT | Countach | Sereno |
| 2 | FAST | Countach | Pioggia |
| 3 | DEFAULT | Audi | Nebbia |

## Installazione

Per giocare procurati una tua copia di **Stunts 1.1** con il manuale e un core [DOSBox Pure per libretro](https://github.com/schellingb/dosbox-pure) per Linux x86-64. Servono anche SDL2 di sistema e un compilatore g++ con C++17. Usa file di provenienza affidabile. Il core è una libreria nativa caricata nel processo.

1. Completa i passaggi dell’anteprima e mantieni attivo l’ambiente virtuale.
2. Sostituisci i percorsi di esempio con quelli locali. Puoi usare uno ZIP con una sola cartella contenente `STUNTS.COM` oppure passare direttamente la cartella.
3. Importa i dati, compila il ponte e il renderer, poi avvia il gioco.

```bash
python3 tools/prepare.py "$HOME/Giochi/STUNTS.zip" \
  --core "$HOME/Giochi/dosbox_pure_libretro.so"
bash motore/build.sh
./Avvia.sh
```

L’importatore ricava dai tuoi file modelli, abitacoli, ritratti e parametri delle vetture. Scrive in `grafica/` e `lingue/`. Per ripetere l’importazione sposta prima entrambe le cartelle in una posizione di backup. Alla richiesta del gioco originale consulta il tuo manuale.

### Lingue e contenuti opzionali

| Funzione | Disponibilità |
| --- | --- |
| Interfaccia Redux | Italiano e inglese. Usa `./Avvia.sh --it` oppure `./Avvia.sh --en`. |
| Testi interni al DOS | Restano quelli della copia importata. Se possiedi una traduzione italiana compatibile, aggiungi `--italian /percorso/cartella` al comando di importazione. La cartella deve contenere i singoli file sostitutivi. |
| Audio | La configurazione base usa il suono DOS. `./Campioni.sh` usa i banchi locali `motori.npz`, `gomme.npz` e `colpi.npz` in `audio/` quando presenti. |
| Roland MT-32 | `./Roland.sh` richiede ROM locali compatibili in `roms/` o nel percorso indicato da `STUNTS_MT32` e un core con supporto appropriato. |
| Ricognizione F1 | Richiede i dati aggiuntivi `percorsi.json`, `quote.json`, `segnali.json` e `linea.npz` in `grafica/`. Questi dati non sono generati dall’importatore pubblico. |

Il progetto conserva piste, record e replay nelle cartelle `partite/IT/DOS/` e `partite/EN/DOS/`. I trofei sono in `partite/trofei.json`. Prima di migrare il gioco salva l’intera cartella `partite/`.

## Comandi

| Tasto | Azione |
| --- | --- |
| Frecce · Invio · Esc | Guida, navigazione, conferma e ritorno |
| A / Z | Marcia superiore / inferiore |
| G / Back | Configurazione del controller |
| F2 / F3 | Cambia angolazione / attiva la visuale a inseguimento |
| Maiusc + F2 | Abbaglianti |
| F4 / Maiusc + F4 | Modelli 3D / schede dei piloti |
| F5 | Apri l’officina a vettura ferma. Tab o Back apre il catalogo |
| F6 / F7 | Attiva o ripristina i danni / ispezione tecnica |
| F8 / Maiusc + F8 | Manuale / carriera |
| F9 / Maiusc + F9 | Aiuto / bacheca dei traguardi |
| F10 / F11 / F12 | Selezione lingua / schermo intero / grafica e strumenti |

Il percorso di configurazione SDL2 è pensato per controller Xbox 360 e Trust GXT 542 Muta Wireless. Verifica assi e grilletti nella schermata di configurazione. Il test automatico usa dispositivi virtuali. La mappatura effettiva dipende dalla modalità del controller e dal driver.

Per entrare direttamente in una sezione usa `./Modelli.sh`, `./Piloti.sh`, `./Trofei.sh`, `./Carriera.sh`, `./Coppa.sh`, `./Tour.sh` o `./Assetto.sh`. Per avviare il menu DOS in inglese usa `./Avvia.sh --classico --en`.

## Codice e ricerca

| Percorso | Cosa contiene |
| --- | --- |
| [gioco.py](gioco.py) | Ciclo principale, lingua, input, video e audio |
| [motore/ponte.cpp](motore/ponte.cpp) | Interfaccia libretro e accesso allo stato della simulazione |
| [motore/poligoni.cpp](motore/poligoni.cpp) | Rasterizzazione, illuminazione, ombre e superfici |
| [cinematica.py](cinematica.py) · [danni.py](danni.py) · [forature.py](forature.py) | Movimento delle parti, propagazione dei danni e stato delle gomme |
| [traguardi.py](traguardi.py) · [medaglie.py](medaglie.py) | Condizioni di sblocco e disegno delle icone |
| [tools/](tools/) | Importazione e decodifica locale delle risorse |
| [metadata/](metadata/) | Misure, ingombri, tempi e telemetria di Coppa e Tour |
| [research/](research/) | Script Java per Ghidra sulle routine di aderenza, assetto e ritmo dei piloti |

Gli script di ricerca presuppongono un progetto Ghidra già preparato sul modulo MCGA della versione studiata. Offset e strutture possono cambiare con altre edizioni DOS. [export_runs.py](tools/export_runs.py) conserva solo i campi di telemetria selezionati nelle 54 registrazioni di gara e azzera il resto di ogni record.

### Verifiche riproducibili

Per rigenerare le tre immagini dell’anteprima anche senza display esegui `SDL_VIDEODRIVER=dummy python3 preview.py --screens`. Il programma controlla che ogni scena abbia una superficie a 8 bit e una palette di 256 colori.

Dopo importazione e compilazione puoi eseguire le prove dalla radice del progetto.

```bash
python3 prova_avvio.py
python3 prova_menu.py --en
python3 prova_gamepad.py
python3 prova_forature.py
python3 prova_traguardi.py
python3 prova_tour.py
```

La prova delle forature usa impulsi sintetici per verificare la posizione stereo dello scoppio su ciascuna ruota. Alcune prove specialistiche, fra cui quelle dei campioni audio e della ricognizione, richiedono dati locali aggiuntivi. Per segnalare un problema indica versione DOS, core, lingua, auto, pista e passi per riprodurlo. Evita di allegare file del gioco o ROM.

## English quick start

Stunts Redux is an independent bilingual project for Linux x86-64. You can run the animated pixel-art showcase with just Python and the dependencies in [requirements.txt](requirements.txt). Run `python3 preview.py`, use the arrow keys to browse scenes and Tab to switch languages.

To drive, supply your own Stunts 1.1 files and a compatible DOSBox Pure libretro core. Install SDL2 and g++, then run these commands from the repository root with the Python environment active.

```bash
python3 tools/prepare.py /path/to/STUNTS.zip --core /path/to/dosbox_pure_libretro.so
bash motore/build.sh
./Avvia.sh --en
```

Press F9 for help, F3 for chase view and Shift + F9 for achievements. The DOS translation, optional sound banks, MT-32 ROMs and track flyover data are separate local inputs. Back up `partite/` before moving your installation.

## Licenza

Il codice originale di Redux è distribuito secondo la [GNU General Public License versione 3](LICENSE) (GPL-3.0-only). [libretro.h](motore/libretro.h) conserva la propria licenza e l’avviso di copyright del team RetroArch.

Stunts Redux è un progetto indipendente, senza affiliazione con i titolari dei marchi o del gioco originale. Le schermate documentano il funzionamento del progetto. La licenza del codice Redux non si estende al gioco DOS, alle risorse di terzi, al core esterno o alle ROM. Il repository non distribuisce questi materiali.
