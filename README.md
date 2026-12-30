# Stunts Redux

![Titolo](docs/immagini/titolo.png)

[![Release](https://img.shields.io/github/v/release/Indr1d-C0ld/Stunts-Redux?label=release)](https://github.com/Indr1d-C0ld/Stunts-Redux/releases/latest) ![Windows](https://img.shields.io/badge/Windows-10%20%7C%2011-0078D6) ![Debian](https://img.shields.io/badge/Debian-13-A81D33) ![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C) ![SDL3](https://img.shields.io/badge/SDL-3-1B3A57) [![GPL-3.0](https://img.shields.io/badge/licenza-GPL--3.0-green)](LICENSE)

**Un simulatore di guida acrobatica in pixel art.** Undici auto simulate pezzo per pezzo, sei avversari che obbediscono alla stessa fisica di chi gioca, sedici piste con salti, giri della morte e avvitamenti, diciannove campionati, una scuola con 36 lezioni, un cantiere per costruire le proprie piste, replay, assetti, carrozzeria, meteo, una giuria che dà punti alle acrobazie, 729 obiettivi, impostazioni voce per voce e una piattaforma aperta per le mod. È ispirato a *Stunts* (1990), ma è un motore nuovo, scritto da zero: C++20 e SDL3, 960×540, 256 colori.

Il gioco è completo così com'è: **non serve il gioco originale** e non ne contiene i file.

**Per cominciare:** [Scaricare](#scaricare) · [Giocare](#giocare) · [Impostazioni e velocità](#impostazioni-e-velocità-di-gioco) · [Il gamepad](#il-gamepad) · [**English**](#english)

**Il gioco:** [Le piste](#le-piste) · [Il cantiere](#il-cantiere-costruire-piste) · [Gli avversari](#gli-avversari) · [La scuola](#la-scuola) · [Campionato e classifiche](#campionato-e-classifiche) · [Le auto](#le-auto) · [La fisica](#come-si-muove-lauto) · [L'assetto](#lassetto) · [La carrozzeria](#la-carrozzeria-vestire-lauto) · [Gli interni](#gli-interni) · [I danni](#i-danni) · [Ora e tempo](#ora-e-tempo) · [Lo spettacolo](#lo-spettacolo) · [Attorno alla pista](#la-vita-attorno-alla-pista) · [Replay e fantasma](#replay-e-fantasma) · [Registro e obiettivi](#registro-statistiche-e-obiettivi)

**Per chi ci mette le mani:** [Le mod](#le-mod) · [Compilare](#compilare) · [Cartelle](#cartelle) · [Prove](#prove) · [File originali](#file-originali) · [Licenza](#licenza)

| | |
|---|---|
| ![Sorpasso di Helen Wheels](docs/immagini/sorpasso.png) | ![Duello al tramonto](docs/immagini/duello_citta.png) |
| ![Giro della morte](docs/immagini/giro_della_morte.png) | ![Avvitamento](docs/immagini/avvitamento.png) |
| ![Abitacolo della Countach](docs/immagini/abitacolo_countach.png) | ![Abitacolo della March](docs/immagini/abitacolo_march.png) |
| ![Ingresso nell'avvitamento](docs/immagini/avvitamento_ingresso.png) | ![Abitacolo della Porsche 962](docs/immagini/abitacolo_962.png) |
| ![Il canyon](docs/immagini/canyon.png) | ![Lungomare, al tramonto](docs/immagini/lungomare.png) |
| ![Salto](docs/immagini/salto.png) | ![Alpi](docs/immagini/alpi.png) |
| ![Deserto, LM002](docs/immagini/deserto.png) | ![Campagna](docs/immagini/campagna.png) |
| ![Sopraelevata, dall'abitacolo della LM002](docs/immagini/sopraelevata_lm002.png) | ![Tubo ostruito, dall'abitacolo della LM002](docs/immagini/tubo_ostruito_lm002.png) |
| ![Porsche 911 tamponata: il motore resta scoperto](docs/immagini/danni_911.png) | ![Delta integrale dopo un urto, dal posto di guida](docs/immagini/danni_delta.png) |
| ![Guardando a destra nella Countach](docs/immagini/portiera_countach.png) | ![Guardando a sinistra nella 962](docs/immagini/portiera_962.png) |
| ![Garage](docs/immagini/garage.png) | ![Scelta della pista](docs/immagini/piste.png) |
| ![Scelta dell'avversario](docs/immagini/avversari.png) | ![Arrivo](docs/immagini/arrivo.png) |
| ![Replay, la vista del regista](docs/immagini/replay.png) | ![Contro il proprio fantasma](docs/immagini/fantasma.png) |
| ![Un campionato a metà](docs/immagini/campionato_stagione.png) | ![Il podio](docs/immagini/campionato_podio.png) |
| ![Una serie di acrobazie aperta](docs/immagini/spettacolo_serie.png) | ![Il giudizio all'arrivo](docs/immagini/spettacolo_arrivo.png) |
| ![La scuola: capitoli, lezioni, medaglie](docs/immagini/scuola.png) | ![Il voto alla fine di una lezione](docs/immagini/scuola_voto.png) |
| ![Le impostazioni](docs/immagini/impostazioni_video.png) | ![Studiare i file del gioco, dal gioco](docs/immagini/mod_studio.png) |
| ![Gli obiettivi](docs/immagini/registro_obiettivi.png) | ![Una corsa nel registro, con la telemetria](docs/immagini/registro_corse.png) |

## Scaricare

I pacchetti pronti sono nella pagina delle [release](https://github.com/Indr1d-C0ld/Stunts-Redux/releases/latest).

| | | |
|---|---|---|
| **Windows** 10 e 11, 64 bit | `stunts-redux-…-windows-x86_64.zip` | si estrae tutta la cartella e si apre `stunts.exe` |
| **Debian** 13 e derivate, amd64 | `stunts-redux_…_amd64.deb` | si installa con `apt`, poi è nel menu dei giochi |
| **Altri Linux**, x86-64 | `stunts-redux-…-linux-x86_64.tar.gz` | si estrae e si avvia `./stunts`; porta con sé SDL3 |

```bash
sudo apt install ./stunts-redux_1.3.1_amd64.deb
```

`SHA256SUMS.txt` contiene le impronte dei tre file. `stunts.exe` non ha una firma digitale: la prima volta Windows può mostrare l'avviso di SmartScreen.

Primati, replay, piste, assetti e mod di chi gioca stanno in una cartella a parte, che disinstallare non tocca: `%APPDATA%\melchior\stunts` su Windows, `~/.local/share/melchior/stunts` su Linux. Per metterli al sicuro basta copiare la cartella.

- **Si scrive senza rischiare ciò che c'è già.** Ogni file si prepara accanto, si controlla che sia arrivato intero sul disco e solo allora prende il posto di quello di prima: col disco pieno, o se il gioco si interrompe, i tempi vecchi restano.
- **Un guasto non si allarga.** I tempi sono righe di testo: una che non si legge si lascia dov'è e le altre valgono. Se si rovinano i conti del registro, si rifanno dalle corse.
- **Un gioco alla volta.** Due copie aperte sugli stessi file si cancellerebbero i tempi a vicenda: la seconda lo dice, e chiede se chiudere o giocare senza salvare.
- **Le fotografie** (F12) stanno nella stessa cartella, col giorno e l'ora nel nome, per esempio `foto_2026-12-30_05-40-39.bmp`, quella qui sotto: non se ne sovrascrive mai una. Se il disco non la accetta il gioco lo dice e si continua a guidare.

| | |
|---|---|
| ![Una fotografia presa con F12: la GTO in volo su Luna park](docs/immagini/foto_volo.png) | ![L'avviso quando una fotografia non si può salvare](docs/immagini/foto_avviso.png) |

### Che cosa serve

- Un computer a 64 bit con Windows 10 (1903 o successivo), Windows 11, Debian 13 o un altro Linux recente: il pacchetto per gli altri Linux vuole glibc 2.38 o successiva, quindi non parte su Debian 12 e Ubuntu 22.04. Il disegno lo fa tutto il processore: non serve una scheda grafica particolare.
- Circa 25 MB di disco, più replay e registro. Nessuna connessione: il gioco non usa la rete.
- Tastiera, oppure un gamepad. Il mouse serve nel cantiere.

### Limiti noti

- La versione per Windows supera le stesse prove di quella per Linux, ma finora solo con Wine: su un Windows vero non è ancora stata provata.
- Se il disco è pieno i tempi vecchi restano, ma il gioco non dice ancora che quello nuovo non è stato scritto.
- La difficoltà degli otto campionati sulle piste comprese è stimata facendoli correre agli avversari, non giocandoli.
- Controllare una mod che contiene livree può fermare la finestra per alcuni secondi.
- Non c'è musica: si sentono motori, gomme, vento, urti e pubblico.
- Il gioco parte in italiano: l'inglese si sceglie in *Impostazioni*, pagina *Gioco*, e resta scelto.

Quello che resta da fare è in [visione e tappe](docs/00_VISIONE.md#che-cosa-resta-aperto). Se qualcosa non va: [segnalazioni](https://github.com/Indr1d-C0ld/Stunts-Redux/issues). La presentazione è nel [diario di Balthasar](https://timrouter.dns.army/?post=225); gli altri nostri giochi sono su [Scenario 12](https://timrouter.dns.army/scenario12/).

## Giocare

Dal menu: *Garage e piste* per scegliere auto, assetto, carrozzeria, pista e avversario; *Subito in pista* per partire e basta; *Campionato* per una stagione intera. Per chi comincia: la pista **Primo giro** e il campionato **Primi Chilometri**.

Il gioco si può avviare anche con delle opzioni. Il comando è `stunts-redux` con il pacchetto Debian, `./stunts` con l'archivio per Linux, `stunts.exe` su Windows, `./gioca.sh` dai sorgenti:

```bash
stunts-redux --pista TRE_CORONE --auto COUN --avversario HW --auto-avversario VETT
```

Senza `--avversario` si corre da soli; senza `--auto-avversario` ha la stessa auto. Con `--demo` guida il computer. `--tempo pioggia` e `--ora notte` scelgono il cielo. `--editor` apre il cantiere, `--replay FILE.replay` rivede una corsa, `--mod` apre la schermata delle mod, `--senza-mod` parte senza, `--controlla-mod CARTELLA` ne controlla una. L'elenco intero è in `--aiuto`.

| Tasti | |
|---|---|
| Frecce o WASD | gas, freno (da fermi: retromarcia), volante |
| Spazio | freno a mano |
| X / Z | marcia su e giù, con il cambio manuale |
| R | rimette in strada poco prima e ripara i guasti: 5 s di penalità più il tempo dell'officina |
| G | rapporto dei danni, poi telemetria del telaio, poi chiude; nel garage sceglie quanto si rompono le auto |
| F1–F5, C | abitacolo, inseguimento, cofano, tribuna, elicottero; C passa alla successiva |
| F6 F7 F8 F9 | cambio automatico, antibloccaggio, trazione, sterzo assistito (nell'avvitamento segue la strada) |
| T, F | rivedi la corsa fin qui; toglie e rimette il fantasma |
| N, H, B, M | navigatore, informazioni, specchietto, muto |
| [ e ], oppure − e + del tastierino | gioco più lento, più svelto |
| V, virgola, punto | guarda indietro, a sinistra, a destra |
| F10, F11, F12 | riempimento dello schermo, schermo intero, fotografia (nella [cartella dei dati](#scaricare), con data e ora) |
| P o Esc | pausa |

Questi sono i tasti di partenza: tutti quelli di guida si cambiano in *Impostazioni*, pagina *Comandi*.

## Impostazioni e velocità di gioco

| | |
|---|---|
| ![Pagina Video](docs/immagini/impostazioni_video.png) | ![Pagina Comandi: due tasti per ogni azione](docs/immagini/impostazioni_comandi.png) |
| ![Pagina Gioco](docs/immagini/impostazioni_gioco.png) | ![In pista al 70%: la velocità è scritta accanto al tempo](docs/immagini/velocita.png) |

*Impostazioni* si apre dal titolo e dalla pausa. Ogni voce spiega che cosa fa, vale subito, si salva da sola e con `Canc` torna com'era; si può riportare all'inizio anche una pagina intera, o tutto.

| Pagina | Che cosa si regola |
|---|---|
| **Video** | schermo intero, quale monitor, misura della finestra, **riempimento** (in proporzione, stirata su tutto, a multipli interi), pixel puliti, netti o morbidi, righe da monitor a tubo, sincronia verticale, limite di quadri, luminosità, contrasto, saturazione, gamma, colori più distinguibili per tre forme di daltonismo, quantità di fumo e polvere, conta dei quadri |
| **Audio** | volume generale e otto volumi separati: motore, gomme, vento, urti, pioggia, pubblico, l'altra auto, squilli; stereo o mono, suono in secondo piano. Cambiandone uno se ne sente un assaggio |
| **Comandi** | gamepad; prontezza di volante e pedali sulla tastiera; **29 azioni con due tasti ciascuna**. Un tasto già usato passa alla nuova azione, e il gioco dice a che cosa serviva |
| **Strumenti** | cronometro, mappa, navigatore, contagiri, accelerazioni, danni, tempo, distacco, radio, frecce, spettacolo, specchietto e notizie degli obiettivi: uno per uno, o tutti insieme |
| **Viste** | vista di partenza, campo visivo, movimento della testa (a zero per chi soffre il mal d'auto), distanza e altezza della telecamera che insegue |
| **Gioco** | velocità, lingua, danni, pubblico, fantasma, i quattro aiuti, rimessa in pista automatica, pausa quando si cambia finestra, mod |

**L'immagine riempie la finestra**, ingrandita o a schermo intero, a qualunque misura. `F10` passa da un modo all'altro anche in corsa, `F11` o `Alt Invio` va a schermo intero.

**La velocità di gioco** va dalla metà al doppio, dalle impostazioni, dalla pausa o con `[` e `]`. Cambia solo il ritmo: la fisica fa gli stessi passi, e la stessa guida dà la stessa corsa. I primati restano onesti: basta un momento sotto il 100% perché il tempo di quella corsa vada in una classifica a parte, e obiettivi, sfide e carriera non la contino. Dal 100% in su è una corsa vera. In campionato non si rallenta.

## Il gamepad

![Comandi del gamepad](docs/immagini/gamepad.png)

Si collega e si gioca: il gioco riconosce il modello e carica il suo profilo. Ce ne sono dodici: **Trust GXT 542 Muta**, Xbox 360, Xbox One, Xbox Series, PlayStation 3, 4 e 5, Switch Pro, Steam Deck, 8BitDo, Logitech F310/F510/F710 e uno generico. Sullo schermo i tasti hanno il nome di quel gamepad.

Con lo schema classico, su un Muta: R2 gas, L2 freno, levetta sinistra volante, levetta destra per guardarsi attorno, R1 e L1 marce, A freno a mano, B guarda indietro, X cambia vista, Y rimette in strada, − rapporto dei danni e telemetria del telaio, + pausa.

Da *Impostazioni*, *Comandi*, *Gamepad*, anche in pausa, si può:

- **scegliere** profilo e schema: classico, arcade (pedali sui tasti), levette (una sterza, l'altra accelera e frena), mancino;
- **cambiare ogni tasto**: ogni azione ne ha fino a due, e il gioco avvisa se ne resta scoperta una indispensabile;
- **tarare** levette e grilletti: zona morta, fondo corsa, curva e prontezza, con le barre che si muovono dal vivo e una taratura guidata che misura quel gamepad;
- **regolare la vibrazione**, una voce per motore, fondo stradale, gomme e urti;
- **insegnare** un gamepad sconosciuto, un tasto alla volta;
- **farne quanti se ne vuole**: le modifiche restano nella cartella di chi gioca, e quelli di libreria si ripristinano sempre.

Se il gamepad si scollega in gara, il gioco va in pausa. Il Muta, su Linux, vibra col Bluetooth; col cavo di solito no.

## Le piste

![Le sedici piste](docs/immagini/piste_nostre.png)

| Pista | Scenario | km | |
|---|---|---|---|
| **Primo giro** `PRIMO_GIRO` | campagna | 2,4 | Curve larghe e rettilinei: per conoscere l'auto prima di chiederle qualcosa. |
| **Lungomare** `LUNGOMARE` | tropici | 3,5 | Palme, un ponte e un salto che perdona. |
| **Centro storico** `CENTRO_STORICO` | città | 4,6 | Curve strette, gallerie e slalom fra i palazzi. Qui i cavalli servono a poco. |
| **Strada bianca** `STRADA_BIANCA` | campagna | 3,6 | Terra battuta fra i campi: si guida di gas, e la coda va dove vuole lei. |
| **Il canyon** `CANYON` | deserto | 5,7 | Quattro salti fra le rocce rosse, e ognuno chiede una velocità diversa. |
| **Passo del Lupo** `PASSO_DEL_LUPO` | Alpi | 3,7 | Abeti ai lati e ghiaccio sotto le ruote. Frenare prima non è un consiglio, è l'unico modo. |
| **Tre corone** `TRE_CORONE` | campagna | 5,9 | Tre giri della morte. Il primo spaventa, il terzo stanca. |
| **Cavatappi** `CAVATAPPI` | tropici | 4,4 | Due avvitamenti e una chiocciola: per un momento il cielo sta sotto. |
| **L'acquedotto** `ACQUEDOTTO` | deserto | 4,1 | Tubi in fila; in qualcuno c'è un blocco, e si passa sulla parete. |
| **Anello veloce** `ANELLO_VELOCE` | città | 4,9 | Paraboliche e rettilinei lunghi: qui si scopre dove finisce il contagiri. |
| **Ponti di neve** `PONTI_DI_NEVE` | Alpi | 3,9 | Viadotti sopra le valli, chiocciole per salirci. Guardare giù non aiuta. |
| **Luna park** `LUNA_PARK` | tropici | 4,5 | Un po' di tutto, una cosa dietro l'altra, prima di avere il tempo di pensarci. |
| **Gran Corniche** `GRAN_CORNICHE` | città | 6,9 | Lunga e varia: gallerie, viadotti e due salti fra i palazzi. Una gara vera. |
| **Pista dei carri** `PISTA_DEI_CARRI` | deserto | 7,3 | Terra, sabbia e dossi, lontano da tutto. La strada più lunga per tornare a casa. |
| **Cresta bianca** `CRESTA_BIANCA` | Alpi | 7,8 | Quasi otto chilometri d'alta montagna: quattro salti, un giro della morte e poche occasioni per tirare il fiato. |
| **Gran teatro** `GRAN_TEATRO` | campagna | 7,6 | Tutte le acrobazie che sappiamo costruire, in una pista sola. Applausi a chi arriva. |

Le ha cercate un programma (`engine/strumenti/piste.cpp`): per ognuna ha costruito 2500 tracciati e ha tenuto il più vicino all'idea di partenza fra quelli che le undici auto finiscono con tutti e sei gli avversari senza una sola rimessa. Sono 1056 corse, e i loro tempi sono quelli delle classifiche.

### Chi possiede il gioco del 1990

Le piste originali non sono comprese, perché appartengono ai loro proprietari. Il gioco però le sa leggere: chi ha una propria copia di *Stunts* può copiare i file `.TRK` nella cartella `piste_1990`, che il gioco crea da sé accanto ai primati. Compaiono nell'elenco dopo le nostre, e si aprono gli undici campionati che le usano. Vanno bene anche i `.TRK` fatti con l'editor di allora.

## Il cantiere: costruire piste

| | |
|---|---|
| ![Il cantiere](docs/immagini/cantiere.png) | ![Il plastico](docs/immagini/cantiere_plastico.png) |

Parte dall'editor del 1990 e tiene lo stesso formato: 30 × 30 celle, gli stessi pezzi, file `.TRK` che apre anche il gioco originale. Da lì in poi:

- **Strade.** 44 famiglie di pezzi in otto scaffali, da girare, specchiare e posare in asfalto, terra o ghiaccio. Con la **penna** si trascina il percorso e curve, incroci e sottopassi si mettono da soli.
- **Terreno.** Colline, laghi e fiumi a pennello: pendii, spigoli e rive si modellano da soli. Cinque scenari.
- **Seleziona, copia, gira, specchia, incolla.** I ritagli si salvano come **stampi**; tredici sono già pronti.
- **Controllo continuo.** Dice se il giro si chiude, dove si interrompe e perché, con lunghezza, curve, acrobazie e tempo previsto.
- **Prova.** F5 dal via, F6 da dove sta il cursore, anche su una strada ancora aperta. Tab riporta al cantiere, nel punto dov'era l'auto.
- **Collaudo.** Le undici auto fanno un giro ciascuna, e si vede quale non ce la fa.
- **Plastico** in tre dimensioni, da girare col mouse. **Pista a caso**, da usare come base. Cinquecento passi di annulla.

![Collaudo con tutte le auto](docs/immagini/cantiere_collaudo.png)

Si usa con mouse, tastiera o gamepad; F1 mostra tutti i tasti. Una pista si scambia in tre modi: il file `.TRK`, il file `.pista` (un testo con titolo, autore, note e percorso) o un **codice** da incollare in un messaggio. Per importarla basta trascinare il file sulla finestra. Le piste originali si aprono come varianti e non si toccano mai; ciò che si cancella o si sovrascrive passa dal cestino, e la bozza in corso si salva da sola.

I formati, tutti aperti, sono in [docs/ricerca/04_gamepad_e_piste.md](docs/ricerca/04_gamepad_e_piste.md).

## Gli avversari

![I sei piloti](docs/immagini/sei_piloti.png)

| | | Forte | Debole |
|---|---|---|---|
| `BR` | Bernie Rubber, l'apprendista | la buona volontà | tutto il resto |
| `OP` | Otto Partz, il professore | strade in piano | salti e altezze |
| `JS` | Joe Stallin, lo stratega | curve e difesa della posizione | lento sul dritto |
| `CC` | Cherry Chassis, a tavoletta | velocità sul dritto | curve strette |
| `HW` | Helen Wheels, la demolitrice | sa fare tutto | si appoggia volentieri |
| `SV` | Skid Vicious, il fuoriclasse | tutto | nessuno, dice lui |

Guidano la loro auto con volante, gas, freno e cambio, sulla stessa fisica e con le stesse penalità di chi gioca. Non accelerano quando restano indietro e non aspettano chi rallenta. L'ordine di forza e i punti deboli vengono dalla tabella delle velocità del gioco del 1990; ritratti, battute e stile di guida sono nuovi. Come si è passati dall'una agli altri: [docs/ricerca/02_sei_piloti.md](docs/ricerca/02_sei_piloti.md).

In gara: distacco sempre visibile, frecce ai lati quando l'altra auto è accanto, scia, urti fra le carrozzerie, il suo motore che si sente arrivare da destra o da sinistra, qualche parola via radio. Vince il tempo finale, penalità comprese. Vittorie e sconfitte contro ciascuno restano scritte.

## Campionato e classifiche

| | |
|---|---|
| ![L'elenco dei campionati](docs/immagini/campionato_elenco.png) | ![In gara: la posizione vera, metro per metro](docs/immagini/campionato_gara.png) |
| ![L'ordine d'arrivo e il giornale](docs/immagini/campionato_giornale.png) | ![Costruire un campionato](docs/immagini/campionato_tavolo.png) |

**Otto campionati** corrono sulle piste comprese col gioco: *Primi Chilometri*, quattro tappe per cominciare; *Coppa della Riviera*, cinque granturismo; *Fuori dall'Asfalto*, le tre integrali fra terra, ghiaccio, neve e sabbia; *I Nottambuli*, sempre al buio; *Il Gran Baraccone*, a testa in giù; *Otto Volanti*, un'auto diversa a ogni tappa; *Fine Corsa*, prototipi e monoposto; *Il Giro Completo*, tutte e sedici. Gli altri undici usano le piste del 1990 e si aprono a chi le ha.

Questi vanno dalla Coppa d'Esordio in quattro tappe alla Grande Stagione in quaranta: la marcia delle LM002, le integrali fra pioggia, neve e sabbia, i prototipi di notte, undici auto in undici tappe, le cinque piste Hell con una sola ripartenza.

| Campionato | Livello | Tappe | Auto | Ripartenze | Piste |
|---|---|---|---|---|---|
| Primi Chilometri | ●○○○○○ | 4 | tutte | libere | comprese |
| Coppa della Riviera | ●●○○○○ | 5 | COUN, FGTO, PC04, ANSX, VETT | 5 | comprese |
| Fuori dall'Asfalto | ●●●○○○ | 5 | AUDI, LANC, LM02 | 5 | comprese |
| I Nottambuli | ●●●○○○ | 6 | tutte | 4 | comprese |
| Il Gran Baraccone | ●●●●○○ | 6 | tutte | 6 | comprese |
| Otto Volanti | ●●●●○○ | 8 | tutte | 5 | comprese |
| Fine Corsa | ●●●●●○ | 6 | P962, JAGU, PMIN | 2 | comprese |
| Il Giro Completo | ●●●●●● | 16 | tutte | 10 | comprese |
| Coppa d'Esordio | ●○○○○○ | 4 | tutte | libere | del 1990 |
| La Marcia degli Elefanti | ●●○○○○ | 5 | LM02 | libere | del 1990 |
| Trofeo Gran Turismo | ●●○○○○ | 7 | COUN, FGTO, PC04, ANSX, VETT | 5 | del 1990 |
| Coppa delle Quattro Ruote | ●●●○○○ | 7 | AUDI, LANC, LM02 | 5 | del 1990 |
| Circo Volante | ●●●●○○ | 7 | tutte | 6 | del 1990 |
| Il Trofeo dell'Ombrello | ●●●●○○ | 7 | tutte | 4 | del 1990 |
| Notti di Durata | ●●●●○○ | 6 | P962, JAGU | 3 | del 1990 |
| Undici Volanti | ●●●●●○ | 11 | tutte | 5 | del 1990 |
| Mondiale Monoposto | ●●●●●○ | 8 | PMIN | 3 | del 1990 |
| La Grande Stagione | ●●●●●● | 40 | tutte | 20 | del 1990 |
| Cinque Gironi | ●●●●●● | 5 | tutte | 1 | del 1990 |

- **Si corre in sette, davvero.** Un avversario è accanto; gli altri cinque fanno la stessa tappa in disparte mentre si guida, con la stessa fisica. La posizione in gara è quella vera, punto per punto della strada. Nessun tempo è tirato a sorte.
- **Fra una tappa e l'altra** si prova la pista, si cambia l'assetto dove è ammesso e si sceglie chi avere accanto. Le ripartenze possono essere contate.
- **Il Giornale dello stuntman** racconta ogni tappa a partire da quello che è successo.
- **Trofei e albo d'oro.** Le stagioni si salvano da sole, e se ne possono tenere aperte quante si vuole.
- **Se ne costruiscono di propri**: fino a sessanta tappe, su qualunque pista chiusa, anche le proprie. È un file di testo che si manda a un amico.

| | |
|---|---|
| ![La classifica di una pista](docs/immagini/classifica_pista.png) | ![La classifica del mondo](docs/immagini/classifica_generale.png) |
| ![Le classifiche auto per auto](docs/immagini/classifica_auto.png) | ![L'albo d'oro](docs/immagini/campionato_albo.png) |

Le **classifiche** mettono i propri tempi accanto a quelli dei sei avversari: per pista, per auto e in generale. I loro tempi sono 3762 corse guidate davvero, ogni pilota con ogni auto su ogni pista, comprese quelle del 1990.

Come funziona, e che cosa ha detto il banco: [docs/ricerca/10_campionato.md](docs/ricerca/10_campionato.md).

## Come si muove l'auto

![La Delta in curva con la telemetria del telaio](docs/immagini/telaio.png)

L'auto non è un blocco unico: è una scocca appoggiata su quattro ruote che hanno un peso loro, e quello che si vede muovere è quello che la simulazione ha calcolato, 480 volte al secondo.

- **Ruote e sospensioni.** Ogni ruota sta fra due molle, quella della sospensione e quella della gomma: sul mosso balla e perde presa. Salendo si inclina e sterza un poco da sola, secondo lo schema di quell'auto. Ammortizzatori, barre, tamponi e fine corsa.
- **Sterzo.** Le ruote inseguono il volante con un piccolo ritardo, e la forza delle gomme torna alle mani: il volante si alleggerisce prima che l'avantreno molli, scatta sulle buche, trema nel gamepad.
- **Telaio.** Avantreno e retrotreno si torcono uno rispetto all'altro. La XJR-9 di carbonio quasi per niente, la Corvette col tetto apribile parecchio.
- **Terreno.** Asfalto, terra, neve, ghiaccio ed erba hanno ognuno la loro ruvidità, sempre la stessa nello stesso punto.
- **In volo.** I pedali muovono il muso: gas lo alza, freno lo abbassa.
- **Pannelli.** Un cofano con gli attacchi rotti sbatte nel vento finché non vola via.

Ogni auto ha i suoi valori, e si leggono nel garage. In gara, premendo G due volte, si apre la telemetria: carico, corsa, inclinazione, gomma e freno di ogni ruota, rollio, torsione, forza alle mani, gli ultimi sei secondi delle molle.

| | |
|---|---|
| ![March in volo: le ruote pendono dai bracci](docs/immagini/sospensioni_march.png) | ![Corvette col cofano alzato dal vento](docs/immagini/cofano_vento.png) |
| ![Telemetria dal posto di guida](docs/immagini/telaio_abitacolo.png) | ![Il garage, con la scheda del telaio](docs/immagini/garage.png) |

Modello, dati, fonti e misure: [docs/ricerca/05_telaio_e_sospensioni.md](docs/ricerca/05_telaio_e_sospensioni.md).

## L'assetto

![L'assetto della March: ali, turbo, benzina, e le misure prese sul piazzale](docs/immagini/assetto.png)

Nel garage, con `A` (o X sul Muta), si apre l'officina. Gomme, altezza, molle, barre, ammortizzatori, freni, rapporti, blocchi, ali, turbo, benzina: ogni voce cambia un pezzo della fisica, e ogni guadagno si paga da un'altra parte.

- **Ogni auto ha le sue voci.** Sulla 962 c'è la rotella del turbo, sulla LM002 le ridotte e i tre blocchi, sulla March le ali da grande ovale, sulla Corvette la chiave del custode. Chi non ha un'ala non ha il cursore dell'ala.
- **Si misura, non si promette.** A ogni modifica il gioco fa correre l'auto su un piazzale e scrive di serie e adesso: accelerazione, frenata, tenuta, terra, neve, rollio, atterraggi, autonomia.
- **Trentatré assetti pronti**, tre per auto, da "Hunaudières" ad "Autocross del parcheggio".
- **Il capomeccanico.** Gli si dice che cosa non va ("In curva si gira", "Dopo i salti rimbalza") e propone lui, mostrando prima che cosa succede.
- **Si salva e si scambia.** Ogni assetto è un file di testo: si copia, si incolla, si manda. Insieme a ogni primato resta l'assetto con cui è stato fatto.
- **Primati a parte.** Di serie, con assetto e con le mod sono tre classifiche separate. Gli avversari corrono sempre con l'auto di serie.
- **Anche in pausa**, dalla voce *Assetto*: se si cambia qualcosa la gara ricomincia.

| | |
|---|---|
| ![Gli assetti pronti della Countach](docs/immagini/assetto_pronti.png) | ![Il capomeccanico](docs/immagini/assetto_capomeccanico.png) |
| ![Ridotte e blocchi della LM002](docs/immagini/assetto_lm002.png) | ![Il garage, con l'assetto montato](docs/immagini/garage.png) |

| Tasti nell'assetto | |
|---|---|
| Tab, su e giù | reparto, voce |
| sinistra e destra | regola; col maiuscolo di cinque in cinque |
| P, C, S | assetti pronti, capomeccanico, salva |
| R, Canc | la voce di serie, tutta di serie |
| Z | annulla |
| Ctrl+C, Ctrl+V | copia e incolla come testo |

Funziona tutto anche col mouse e col solo gamepad. Voci, campi, misure e fonti: [docs/ricerca/06_assetto.md](docs/ricerca/06_assetto.md).

## La carrozzeria: vestire l'auto

![La Delta vestita da safari](docs/immagini/carrozzeria.png)

Nel garage, con `V` (o Y sul gamepad), si apre la carrozzeria. L'auto vera sta sullo schermo e cambia mentre si sceglie. **Cambia solo come si vede**: peso, aria, danni e primati restano quelli.

- **Vernice.** Le tinte di fabbrica di ogni auto, oppure una propria, fatta con tre barre o scrivendo il codice. Sette finiture: lucida, metallizzata, perlata, cangiante, satinata, opaca, cromata. A parte specchietti e ali.
- **Livrea.** Ventidue disegni che vanno bene per tutte e quarantuno fatti per una sola: il ventaglio di Montecarlo e la punta di Pikes Peak per la Quattro, le onde psichedeliche per la 911, i nastri di seta per la XJR-9, i tagli da macelleria per la 962. Due colori da scegliere, la fascia sul parabrezza e una scritta propria.
- **Numero**, da 0 a 999: tabella, carattere, colori, posto.
- **Ruote.** Tredici cerchi comuni e quarantuno pensati per le singole auto, con razze e bordo di colore diverso; fianco delle gomme bianco, a filo, con le scritte.
- **Vetri, fari e targa.** Dai chiari agli specchiati, fari gialli alla francese, e sulla targa si scrive ciò che si vuole.
- **Dentro.** Plancia, sedili, volante, casco, tuta, guanti: volante, maniche e guanti si vedono guidando.
- **Accessori suoi.** Portasci e lampeggiante per la 911, fanaliera e ruota di scorta per la Delta, portapacchi, verricello e presa d'aria alta per la LM002, persiana e scarichi laterali per la Corvette.
- **Cinquantaquattro vesti pronte**, quasi cinque per auto, ognuna con la sua storia; oppure una **a sorpresa**, scelta a caso ma con gusto.
- **Si salva e si scambia.** Una veste è un testo: si copia, si incolla, si manda, si porta su un'altra auto. Ciò che si toglie finisce in un cestino.
- **Si vede dappertutto**: in corsa, nel fantasma, nei replay, che ricordano com'era vestita quel giorno. E i sei avversari hanno la loro livrea e il loro numero.

![Dodici vesti pronte](docs/immagini/vesti_undici.png)

![Le livree dei sei avversari](docs/immagini/vesti_avversari.png)

| | |
|---|---|
| ![Gli accessori della Delta](docs/immagini/carrozzeria_accessori.png) | ![Dentro: casco, volante, guanti](docs/immagini/carrozzeria_dentro.png) |
| ![Le vesti: salvare, confrontare, copiare, portare su un'altra auto](docs/immagini/carrozzeria_altro.png) | ![Scegliere il disegno della livrea](docs/immagini/carrozzeria.png) |

| Tasti nella carrozzeria | |
|---|---|
| Tab, su e giù | reparto, voce |
| sinistra e destra, INVIO | cambia, oppure sceglie dal riquadro in basso o scrive |
| P, C, S | vesti pronte, a sorpresa, salva |
| R, Canc, Z | voce di serie, tutta di serie, annulla |
| M | altro: confronta, porta su un'altra auto, cartella |
| Ctrl C, Ctrl V | copia e incolla la veste come testo |
| mouse, `,` e `.` | gira l'auto; la rotella avvicina |

## Gli interni

![Le undici plance](docs/immagini/interni_undici.png)

Ogni auto ha il suo posto di guida: architettura, materiali, volante, strumenti e linee.

- **Materiali veri.** Pelle, scamosciato, radica, carbonio, alluminio spazzolato, vernice raggrinzita, tessuto: ognuno con la sua grana, smussi, ombre e cuciture.
- **Linee proprie.** NSX, Corvette e 911 avvolgono chi guida. Countach, Quattro, Delta e LM002 sono tese, con i bordi imbottiti. La stessa mano disegna finestrini, portiere e sedili.
- **Le spie funzionano**: olio, acqua, batteria, freno a mano, ABS, antislittamento, riserva, turbo, cambiata, fari. L'orologio segna l'ora della corsa.
- **Girando la testa** si vedono portiera, sedile accanto, cinture, tasche, manovelle o alzavetri, secondo l'auto. I colori scelti nella personalizzazione arrivano anche lì.

| | |
|---|---|
| ![Honda NSX](docs/immagini/abitacolo_nsx.png) | ![Portiera della Ferrari GTO](docs/immagini/portiera_gto.png) |
| ![Portiera della LM002, con la radica](docs/immagini/portiera_lm002.png) | ![Porsche 962](docs/immagini/abitacolo_962.png) |

Che cosa viene da fonti e che cosa è ricostruito, soprattutto per le tre auto da corsa: [docs/ricerca/12_interni.md](docs/ricerca/12_interni.md).

## Ora e tempo

![La scelta dell'ora e del tempo](docs/immagini/ora_e_tempo.png)

Dalla scelta della pista o dell'avversario, tasto `C` (X sul Muta), oppure dalla pausa. Dalla finestra si vede com'è fuori.

- **Cinque ore**: la solita del posto, alba, pieno giorno, tramonto, notte. Di notte si vede dove arrivano i fari della propria auto, e un faro rotto si paga.
- **Dieci tempi**: sereno, nuvoloso, nebbia, pioggerella, pioggia, temporale, strada che si asciuga, acquazzone in arrivo, neve, tempesta di sabbia. Oppure a sorpresa.
- **La strada cambia davvero.** Pozze sempre negli stessi punti, acquaplaning ruota per ruota, raffiche di traverso. Le auto da corsa montano le gomme da pioggia, Quattro e Delta le chiodate. Gli avversari trovano la stessa acqua e guidano di conseguenza.
- **Primati a parte** per ogni tempo che bagna o copre la strada. Ora, nuvole e nebbia cambiano solo ciò che si vede: lì valgono i primati di sempre.
- **Le gomme segnano l'asfalto**, e i segni restano.

| | |
|---|---|
| ![Pioggia di notte](docs/immagini/notte_pioggia.png) | ![Neve, Delta integrale](docs/immagini/neve.png) |
| ![Di notte con la Porsche 962](docs/immagini/notte_962.png) | ![Guidare la 962 di giorno](docs/immagini/abitacolo_962.png) |
| ![Temporale di notte, dall'abitacolo](docs/immagini/notte_abitacolo.png) | ![Dopo la pioggia, l'arcobaleno](docs/immagini/arcobaleno.png) |
| ![Alba](docs/immagini/alba.png) | ![Tramonto](docs/immagini/tramonto.png) |
| ![Nebbia](docs/immagini/nebbia.png) | ![Strisciate sull'asfalto](docs/immagini/strisciate.png) |

Fisica, misure e limiti: [docs/ricerca/09_tempo_e_ora.md](docs/ricerca/09_tempo_e_ora.md).

## Lo spettacolo

| | |
|---|---|
| ![Una serie aperta: 3.610 punti, per due](docs/immagini/spettacolo_serie.png) | ![Il giudizio all'arrivo: platino](docs/immagini/spettacolo_arrivo.png) |

Una giuria guarda come si guida e dà punti alle acrobazie. Il tempo resta il tempo: lo spettacolo è un secondo modo di vincere sulla stessa pista, e non serve accenderlo.

- **Dieci figure**: salto, capriola, giro della morte, avvitamento, sulla parete, slalom, di traverso, piroetta, su due ruote, sorpasso. Ognuna vale secondo quanto è lunga, veloce o ampia, e un salto atterrato senza strisciare vale di più.
- **La serie.** Le figure si sommano finché non passano cinque secondi di calma. Ogni figura *diversa* alza il moltiplicatore di mezzo punto, fino a ×5. Un incidente o una rimessa in pista fanno perdere la serie; una botta la chiude senza moltiplicatore.
- **Ogni auto ha la sua specialità**, che vale di più e ha un nome:

| Auto | Figura | Come si chiama |
|---|---|---|
| Acura NSX | slalom | Filo di seta |
| Audi Sport quattro | di traverso | Coda da rally |
| Lamborghini Countach | di traverso | Corna di traverso |
| Ferrari GTO | piroetta | Tarantella |
| Jaguar XJR-9 | giro della morte | Salto del giaguaro |
| Lancia Delta | salto | Volo sul colle |
| Lamborghini LM002 | su due ruote | Rinoceronte ballerino |
| Porsche 962 | sulla parete | Pipistrello di Le Mans |
| Porsche 911 | di traverso | Pendolo di Stoccarda |
| March IndyCar | avvitamento | Cavatappi dell'Indiana |
| Corvette | piroetta | Ciambella americana |

- **Quattro medaglie per pista**, con soglie calcolate da ciò che la pista offre: valgono da subito anche per quelle costruite nel cantiere. Chi guida pulito prende di solito il bronzo; per l'oro bisogna cercarsele.
- **Niente trucchi.** Lo stesso pezzo di strada paga una volta sola, quindi girare in tondo non rende.
- **Primati a parte**, per pista e per auto, con la medaglia accanto nella scelta della pista. Ci sono anche 36 obiettivi.

La giuria legge la fisica e non la tocca: tempi, replay e fantasmi restano identici. Il riquadro in corsa si toglie da *Impostazioni*, *Strumenti*. Il listino è un file che una mod può cambiare, e allora i punti vanno in una classifica separata.

Come sono state scelte le soglie: [docs/ricerca/13_spettacolo.md](docs/ricerca/13_spettacolo.md).

## La scuola

| | |
|---|---|
| ![Capitoli, lezioni e quattro medaglie per ognuna](docs/immagini/scuola.png) | ![Il voto: che cosa serviva e che cosa si è fatto](docs/immagini/scuola_voto.png) |
| ![In corsa: la misura, la prossima medaglia, ciò che serve](docs/immagini/scuola_gara.png) | ![Una lezione su due ruote](docs/immagini/scuola_auto.png) |

Dal titolo, *La scuola*: 36 lezioni corte in sette capitoli, dalla prima curva all'esame. Ogni lezione ha la sua auto, una pista corta fatta apposta (sono sedici, e non compaiono altrove), una cosa sola da imparare e quattro medaglie.

| Capitolo | Lezioni | Che cosa si impara |
|---|---|---|
| Il volante | 6 | traiettoria, partenza, frenata senza antibloccaggio, cambio a mano, curve strette, velocità |
| In aria | 3 | stacco, atterraggio, due salti in fila |
| Sottosopra | 4 | giro della morte, avvitamento, tubo ostruito, paraboliche |
| Di traverso | 4 | derapata, terra, testacoda voluto, ghiaccio |
| Il tempo che fa | 5 | pioggia, acquaplaning, notte, nebbia, sabbia |
| Il carattere delle auto | 11 | una per auto: la figura che sa fare meglio delle altre |
| L'esame | 3 | un sorpasso, il numero completo, il diploma |

- **Il maestro.** Con `M` la lezione la fa lui, con la stessa auto e la stessa fisica: freno a mano, controsterzo, piroette, due ruote. Poi `Invio`, e tocca a te. In ogni lezione prende almeno l'argento: ciò che si chiede si può fare.
- **Mentre guidi** un riquadro dice la misura, la medaglia che puoi ancora prendere e ciò che serve, spuntato man mano.
- **Certi aiuti si spengono**, quando la lezione è imparare a farne a meno. Le tue impostazioni non cambiano.
- **Il grado** cresce con le medaglie, da Passeggero a Maestro. Ci sono 25 obiettivi.
- **Si può rallentare il gioco** per imparare un gesto; il voto però si prende a velocità piena. Le lezioni non toccano primati, classifiche e registro.

Una mod può aggiungere lezioni e capitoli: sono file di testo, e la guida è in *Mod*, *Studia il gioco*, *La scuola*. Come sono state scelte le soglie: [docs/ricerca/14_scuola.md](docs/ricerca/14_scuola.md).

## La vita attorno alla pista

| | |
|---|---|
| ![Deserto: cowboy, ombrelloni e un commissario](docs/immagini/vita_deserto.png) | ![Tropici, con l'ambulanza dietro le transenne](docs/immagini/vita_tropici.png) |
| ![Montagna: berretti di lana e giacche a vento](docs/immagini/vita_montagna.png) | ![Città all'alba, col furgone della televisione](docs/immagini/vita_citta.png) |
| ![Campagna al tramonto](docs/immagini/vita_campagna.png) | ![Una mucca al pascolo](docs/immagini/vita_mucca.png) |
| ![Un delfino in salto](docs/immagini/vita_delfino.png) | ![Dopo un incidente arriva un commissario](docs/immagini/vita_soccorso.png) |

Attorno alle piste c'è gente, e non è la stessa dappertutto. Ogni scenario ha i suoi vestiti, i suoi animali, i suoi mezzi, il suo cielo e i suoi suoni.

- **Il pubblico** sta dove succede qualcosa: partenza, salti, giri della morte. Applaude chi passa veloce, si alza in piedi per un salto riuscito, si mette le mani nei capelli per un incidente. Con la pioggia apre gli ombrelli, col brutto tempo e di notte è meno.
- **I commissari** espongono la bandiera giusta e corrono da chi ha avuto un incidente, con l'estintore se l'auto brucia.
- **Animali**: 29 specie, ognuna col suo modo di muoversi, le sue ore e la sua distanza di fuga.
- **Cielo**: mongolfiere, dirigibili, un biplano con lo striscione, l'elicottero della televisione, parapendii, aquiloni. Quelli leggeri restano a terra quando il tempo è brutto.
- **Oggetti**: coni, balle, ombrelloni e transenne volano via se li si prende. **Le persone e gli animali no**: si scansano sempre, a qualunque velocità.

Non tocca la guida: la corsa è identica bit per bit con e senza nessuno attorno, e i primati sono gli stessi. Dalla pausa si sceglie *Pubblico e animali: nessuno, pochi, tutti*.

![Il taccuino degli avvistamenti](docs/immagini/vita_taccuino.png)

Per la vita attorno alla pista ci sono 58 obiettivi, con le loro icone:

![Le icone degli obiettivi della vita attorno alla pista](docs/immagini/vita_obiettivi.png)

Nel registro c'è il **taccuino**: 35 abitanti da avvistare, con la loro nota. Finché non si incontrano resta la sagoma. Ci sono 58 obiettivi in più, e le mod possono cambiare gli abitanti di ogni scenario. Dettagli: [docs/ricerca/11_vita_attorno_alla_pista.md](docs/ricerca/11_vita_attorno_alla_pista.md).

## Replay e fantasma

![La striscia del replay: velocità, segnalibri, comandi](docs/immagini/replay.png)

Ogni gara si registra da sola, dal semaforo all'arrivo. Con `T` (all'arrivo Y sul Muta, in gara dalla pausa) si rivede; poi si torna dov'era.

- **Otto viste.** Abitacolo, inseguimento, cofano, tribuna, elicottero, vicino a una ruota, orbita da girare col mouse, e il **regista**, che sceglie da solo.
- **Una striscia che racconta la corsa.** Il profilo della velocità, e i segnalibri di salti, botte, guasti, sorpassi, rimesse e arrivo: si salta dall'uno all'altro. Da un ottavo di velocità a otto volte, avanti e indietro, fino al singolo fotogramma.
- **Si segue anche l'altro**, col suo rapporto dei danni e la sua telemetria.
- **Si guida da lì.** Due volte Invio, in un punto qualunque: utile per imparare un pezzo difficile. Non vale per i primati.
- **Il fantasma.** La corsa migliore su ogni pista, con ogni auto, si conserva da sola e la volta dopo corre accanto, in trasparenza, col distacco al centesimo. Prima del via si può scegliere invece la più veloce della pista, o un replay qualunque.
- **Si scambia.** Un `.replay` pesa meno di 100 kB al minuto: si manda a un amico, che lo rivede o ci corre contro. Le piste originali dentro non ci sono mai; quelle costruite da chi gioca sì.

| | |
|---|---|
| ![Vicino alla ruota](docs/immagini/replay_ruota.png) | ![In orbita attorno all'auto](docs/immagini/replay_orbita.png) |
| ![Dall'elicottero](docs/immagini/replay_elicottero.png) | ![L'elenco dei replay](docs/immagini/replay_elenco.png) |
| ![Il fantasma](docs/immagini/fantasma.png) | ![Contro chi correre](docs/immagini/fantasma_scelta.png) |

| Tasti nel replay | |
|---|---|
| Spazio | ferma e va |
| sinistra e destra | 5 s; con Ctrl 1 s, col maiuscolo un fotogramma |
| su e giù | velocità |
| PagSu e PagGiù, Inizio e Fine | segnalibri, inizio e fine della corsa |
| C, 1–8 | vista |
| Tab, G, F | segui l'altro, danni e telemetria, fantasma |
| S, H | salva fra i replay, nascondi la striscia |
| Invio due volte | guida da qui |

Si registrano i comandi e non le immagini: la fisica è deterministica, quindi la corsa si rifà identica, bit per bit. Se un'auto intanto è cambiata si rivede lo stesso, dalla traccia, senza danni. Windows e Linux arrotondano in modo un po' diverso, ma quattro replay di Linux rifatti con la versione per Windows sono tornati uguali entro un millimetro; se uno non tornasse, si vedrebbe la traccia. Formato, misure e limiti: [docs/ricerca/07_replay_e_fantasma.md](docs/ricerca/07_replay_e_fantasma.md).

## Registro, statistiche e obiettivi

| | |
|---|---|
| ![La notizia di un obiettivo, in corsa](docs/immagini/obiettivo.png) | ![Le statistiche della carriera](docs/immagini/registro_statistiche.png) |

Dal menu, *Registro e obiettivi*. Quattro pagine: si cambia con Tab o coi dorsali del gamepad.

- **729 obiettivi**, ognuno con la propria icona: 152 serie dal bronzo al platino e 121 imprese da fare in una corsa sola. Ogni auto e ogni avversario hanno i loro. Si raggiungono nel momento in cui succede la cosa, con una notizia e una fanfara che non fermano la gara; quelli che mancano sono in grigio e si colorano man mano che ci si avvicina.
- Sette imprese chiedono di vincere uno dei campionati sulle piste del 1990, e qualche ultimo grado conta più piste di quante ce ne siano comprese: ci si arriva anche con le proprie, con quelle delle mod o con quelle originali.
- **Le corse**, tutte, anche quelle lasciate a metà: trenta misure ciascuna e la telemetria ogni 10 metri (velocità, giri, pedali, accelerazioni, quota), con il distacco dal primato punto per punto.
- **Il taccuino**: chi si è avvistato attorno alla pista.
- **Le statistiche**: carriera, acrobazie, guida, danni, auto, piste, rivali, record, ora e tempo, campionati.

Sono file di testo e CSV nella cartella del giocatore, sotto `registro/`: si aprono con O. Le corse con auto di mod hanno conti separati. I primati e le sfide fatti prima che il registro esistesse contano già.

![Le 729 icone](docs/immagini/tutti_gli_obiettivi.png)

Come funziona e come sono state scelte le soglie: [docs/ricerca/08_registro_e_obiettivi.md](docs/ricerca/08_registro_e_obiettivi.md).

## I danni

| | |
|---|---|
| ![NSX colpita davanti e di fianco](docs/immagini/danni_nsx.png) | ![Rapporto dei danni della Countach](docs/immagini/danni_rapporto.png) |

![Una Countach ridotta male, da quattro lati](docs/immagini/danni_countach.png)

Ogni auto è divisa in parti, da 41 a 50: pannelli, vetri, luci e ali, organi meccanici, e per ogni ruota sospensione, freno, cerchio e gomma. Ogni pannello ha materiale e spessore, ogni organo un posto preciso nell'auto e una resistenza. Un urto schiaccia la struttura di tanto quanto serve ad assorbirne l'energia, e si rompe ciò che quello schiacciamento raggiunge. Così la 911 teme i tamponamenti, perché ha il motore a sbalzo; la Countach i colpi di fianco, dove ha i radiatori; la Sport quattro le testate.

- **Si vede.** La lamiera si piega dove è stata colpita, la vetroresina si crepa e vola via, sotto compaiono telaio e motore, il parabrezza si incrina davanti agli occhi, il radiatore fuma.
- **Si sente.** Meno coppia, marce che non entrano, volante storto, una gomma a terra che tira, freni deboli; nel suono, colpi persi, scarico aperto, lamiera e vetri.
- **Si legge.** Con G il rapporto: ogni parte con il suo stato, temperature, pressioni, che cosa cambia nella guida e il registro degli ultimi guasti.
- **Si sceglie.** Spenti, solo a vista, ridotti o reali, dal garage o dalla pausa. Gli avversari hanno gli stessi guasti.

Materiali, resistenze, fonti e misure: [docs/ricerca/03_danni.md](docs/ricerca/03_danni.md).

## Le auto

| Auto | | Motore | CV | 0-100 | 400 m | Massima | 100-0 | Tenuta |
|---|---|---|---|---|---|---|---|---|
| **Honda NSX 3.0 (Acura NSX)**, 1990 | `ANSX` | V6 90° 3.0 aspirato, 24 valvole VTEC | 274 | 6,3 s | 14,3 s | 277 km/h | 38 m | 0,91 g |
| **Audi Sport quattro**, 1984 | `AUDI` | 5 cilindri in linea 2.1 turbo, 20 valvole | 306 | 5,4 s | 13,8 s | 253 km/h | 40 m | 0,87 g |
| **Lamborghini Countach 25° Anniversario**, 1988 | `COUN` | V12 60° 5.2 aspirato, 48 valvole | 455 | 5,4 s | 13,4 s | 295 km/h | 40 m | 0,85 g |
| **Ferrari GTO (288 GTO)**, 1984 | `FGTO` | V8 90° 2.9 biturbo, 32 valvole | 400 | 5,7 s | 13,4 s | 303 km/h | 40 m | 0,85 g |
| **Jaguar XJR-9 IMSA**, 1988 | `JAGU` | V12 60° 6.0 aspirato, 24 valvole | 628 | 2,8 s | 10,2 s | 311 km/h | 25 m | 1,41 g |
| **Lancia Delta HF integrale 16v**, 1989 | `LANC` | 4 cilindri in linea 2.0 turbo, 16 valvole | 200 | 6,9 s | 15,2 s | 219 km/h | 41 m | 0,85 g |
| **Lamborghini LM002**, 1986 | `LM02` | V12 60° 5.2 aspirato, 48 valvole | 450 | 9,5 s | 17,0 s | 203 km/h | 52 m | 0,67 g |
| **Porsche 962 IMSA GTP**, 1988 | `P962` | 6 cilindri boxer 3.0 turbo, raffreddato ad aria | 649 | 3,0 s | 10,2 s | 337 km/h | 25 m | 1,26 g |
| **Porsche 911 Carrera 4 (964)**, 1989 | `PC04` | 6 cilindri boxer 3.6 aspirato, raffreddato ad aria | 250 | 6,5 s | 14,8 s | 262 km/h | 39 m | 0,88 g |
| **March 90P-Porsche IndyCar**, 1990 | `PMIN` | V8 90° 2.65 turbo a metanolo, 32 valvole | 738 | 2,9 s | 9,7 s | 299 km/h | 22 m | 1,52 g |
| **Chevrolet Corvette ZR-1**, 1990 | `VETT` | V8 90° 5.7 aspirato LT5, 32 valvole | 380 | 5,7 s | 13,7 s | 289 km/h | 37 m | 0,91 g |

Sono le prestazioni che le auto hanno davvero in gioco, misurate dal banco (`banco prestazioni`), che le confronta con quelle pubblicate. Ognuna ha massa, motore, cambio, gomme, freni, aerodinamica, carrozzeria, abitacolo, suono, punti deboli e guanti del pilota suoi. I dati sono in `data/auto/*.toml`, con le fonti in [docs/ricerca/01_undici_auto.md](docs/ricerca/01_undici_auto.md).

Le undici carrozzerie sono ridisegnate una per una guardando le foto delle auto vere (della March non ne abbiamo trovate: segue le misure e la sagoma delle IndyCar del tempo). Parafanghi che si allargano, fughe incise, cerchi con una profondità, vetri trasparenti con sedili, volante e pilota. Ognuna ha i suoi segni: la cupola nera e l'ala fusa ai fianchi della NSX, le tre branchie e i fanali tondi della GTO, la conchiglia del cofano e i quattro fanali quadrati della ZR-1, i quattro fari e la bocca bordata di rosso della Delta, il cassone con la ruota di scorta della LM002. Livree e targhe sono inventate. Quando un assetto cambia la forma si vede: l'ultima in basso è la Jaguar da Le Mans, con le ruote dietro coperte.

![Le undici auto, davanti](docs/immagini/carrozzerie_davanti.png)
![Le undici auto, dietro](docs/immagini/carrozzerie_dietro.png)

![La Countach da quattro lati](docs/immagini/carrozzeria_countach.png)
![La 911 da quattro lati](docs/immagini/carrozzeria_911.png)

## Le mod

| | |
|---|---|
| ![La schermata delle mod](docs/immagini/mod.png) | ![Il garage con un'auto in più](docs/immagini/garage_mod.png) |
| ![Studia il gioco: la scheda di un'auto](docs/immagini/mod_studio.png) | ![Altro: opzioni, gruppi, ricerca, cestino](docs/immagini/mod_altro.png) |

Chiunque può aggiungere o cambiare **auto, carrozzerie, vesti e livree, cruscotti, avversari, piste, stampi, profili di gamepad, scenari, abitanti, caratteri, testi, obiettivi, icone, campionati, lezioni della scuola e il listino dello spettacolo**. Una mod è una cartella di file di testo e immagini, senza codice: si guarda dentro con un editor qualunque.

- **Si installa** trascinando un `.stuntsmod` sulla finestra, o dalla voce *Mod* del menu. Prima si vede chi l'ha fatta, che cosa contiene e con che licenza.
- **Si accende, si spegne e si ordina** in gioco: se due mod cambiano la stessa cosa vince quella più in basso, e il gioco lo dice.
- **Si crea** dal gioco, con `N`: nasce già pronta da modificare, e tornando nella schermata il gioco rilegge da solo i file cambiati.
- **Si studia da dentro.** *Tab*, *Studia il gioco*: tutti i file con cui è fatto il gioco, divisi in diciassette generi, si leggono lì, ognuno con la sua pagina di guida, e con `Invio` si copiano in una mod per cambiarli.
- **Può lasciare delle scelte.** Chi la scrive dichiara le opzioni, chi la usa le cambia dal menu: *Notte fonda* ha la luna alta, piena o coperta.
- **Si raggruppa.** Un gruppo è un insieme di mod col suo ordine: uno per ogni modo di giocare, e si passa dall'uno all'altro in un colpo.
- **Si cerca, si filtra, si riprende.** Ricerca per nome, autore o contenuto; quelle tolte stanno nel cestino e tornano con `Invio`. Ogni mod dice che cosa sostituisce e chi, sopra di lei, ha preso il suo posto.
- **Si dà agli altri** con `E`: il gioco la controlla e fa il pacco.
- **Non fa danni.** Un file sbagliato si rifiuta dicendo riga e motivo, e le altre mod continuano a funzionare. Un'auto cambiata ha primati suoi.

Quattro sono già dentro, spente: **Zanzara 700** (un'auto intera con i suoi obiettivi, spiegata riga per riga), **Circolo dei colli** (quattro piste, un pilota, uno stampo), **Notte fonda** (i cinque scenari al buio), **English** (tutto il gioco in inglese).

La guida per farne: [docs/MOD.md](docs/MOD.md).

## Compilare

Servono CMake, Ninja, un compilatore C++20 e SDL3 3.2 o successiva. Su Debian 13:

```bash
sudo apt install cmake ninja-build g++ libsdl3-dev
```

```bash
git clone https://github.com/Indr1d-C0ld/Stunts-Redux.git
```

```bash
cd Stunts-Redux && ./gioca.sh
```

Con `STUNTS_BUILD=/altra/cartella` davanti al comando si compila lì invece che in `engine/build`. Le uniche librerie di terzi, oltre a SDL3, sono nel repository: toml++ per leggere le schede e doctest per le prove.

La versione per Windows si compila da Linux con [llvm-mingw](https://github.com/mstorsjo/llvm-mingw/releases) e la SDL3 per MinGW: `tools/windows.cmake` dice dove metterli. `tools/prove-windows.sh` lancia le prove con Wine, `tools/pacchetto.sh` prepara i tre pacchetti.

## Cartelle

| | |
|---|---|
| `engine/nucleo` | fisica, danni, piste, percorso, piloti, regole della gara e del duello |
| `engine/grafica` | tavolozze, rasterizzatore, scenari, carrozzerie, abitacoli, ritratti |
| `engine/piattaforma`, `engine/app` | finestra, suono, gioco, strumenti |
| `engine/strumenti` | `volti`, il programma che scolpisce e dipinge i sei ritratti; `sagome`, che fotografa le auto per le icone; `piste`, che ha cercato le sedici piste; `emblema.py`, che disegna l'icona del gioco |
| `data` | auto, piloti, forme, vesti, cruscotti, gamepad, stampi, caratteri, obiettivi, icone, campionati, abitanti degli scenari, piste, tempi degli avversari: tutto testo tranne le piste, i ritratti e le miniature delle auto, si modifica senza ricompilare |
| `tools` | i pacchetti, la compilazione e le prove per Windows |
| `mod` | le quattro mod comprese col gioco, buone anche come esempio |
| `docs` | [visione e tappe](docs/00_VISIONE.md), [guida delle mod](docs/MOD.md), ricerca, immagini |

## Prove

```bash
engine/costruisci.sh --prove
```

Sono 210. Quelle che hanno bisogno delle piste del 1990 si saltano da sole dove i file non ci sono: ne restano 145.

Prestazioni contro i valori pubblicati, 41 piste chiuse, senza gradini e con la carreggiata libera, giri completi ripetibili bit per bit, finestre di velocità dei salti verificate saltando e mai chieste più basse del necessario, strade senza onde dove si torcono, traiettoria senza spigoli dopo i salti, frenata finita prima dei dossi, la LM002 pulita dove si ribaltava, nessun gradino dove due salti si incrociano, guida coi soli tasti, avvitamento preso piano e veloce, tavolozze, quadri ripetibili, frequenza degli scoppi di ogni motore. Per i danni: ogni auto diversa dalle altre, più forte si picchia più si rompe, un tocco non lascia guasti, ogni guasto cambia la guida, l'officina ripara la meccanica e non la carrozzeria, un'auto intatta corre identica con i danni accesi o spenti, il disegno si piega quanto dice la fisica. Per gli avversari: ordine e distacchi dell'originale, duelli ripetibili, urti che conservano la quantità di moto, scia, sorpassi puliti, auto ferme che non fanno da tappo, la coda nell'avvitamento, colori dei ritratti, il giro completo dei menu fino alla rivincita. Per i gamepad: ogni profilo completo e riletto identico, il Muta riconosciuto via cavo e via Bluetooth, risposta delle levette, taratura, vibrazione. Per il cantiere: ogni pezzo girato e specchiato contro la geometria vera, le piste originali riscritte byte per byte e in codice, stampi, archivio, l'editor usato con mouse, tasti e gamepad, la prova in pista e il ritorno. Per il telaio: ogni ruota porta il suo peso, una caduta non restituisce più di quello che ha preso, la scocca si corica e affonda sulle sue molle, lo sterzo insegue le mani, i pedali muovono il muso in volo, ogni auto ha un carattere diverso, i pannelli allentati si aprono e si richiudono. Per le mod: carta d'identità, pacchi rovinati, conflitti, ricarica, primati separati, file scritti a caso che non fanno mai cadere il gioco. Per replay e fantasma: ogni salto nel tempo ritrova la stessa corsa bit per bit, un file riletto la rifà identica, seimila file rovinati e nessuna caduta, le piste del 1990 mai nei file, tre classi di fantasmi separate, tutto anche col solo gamepad. Per il registro: ogni icona diversa e disegnabile, ogni corsa scritta una volta sola, i conti rifatti da zero che tornano uguali, le corse con le mod a parte, una riga rovinata che non porta via le altre. Il tempo: asciutto identico a prima a ogni ora, stessa pioggia stessa corsa, primati che non si mescolano. Per il campionato: ogni pista, auto e icona nominata esiste, punti e spareggi, una stagione intera giocata dai menu con ripartenze, ritiro e gioco chiuso a metà, le corse in disparte identiche se rifatte, i tempi delle classifiche ricorsi. Per la carrozzeria: la fisica non la vede, ogni livrea, cerchio e accessorio di ogni auto si dipinge davvero, si annulla, si salva e si ritrova, il replay ricorda la sua, un valore sconosciuto non ferma la corsa. Per la vita attorno alla pista: nessuno a meno di tre metri dall'asfalto, nessuno toccato da un'auto lanciata sulla gente fino a 240 km/h, la corsa identica con e senza pubblico, ogni abitante del taccuino che si può incontrare davvero, ogni suono udibile e mai saturo. Per gli interni: undici plance diverse, niente fra gli occhi e la strada, ogni spia che si accende e che le mani non coprono, i file sbagliati che dicono riga e motivo. Per le impostazioni: l'immagine tocca i bordi della finestra a ogni misura, ogni voce scritta e riletta uguale, un tasto che non fa mai due cose, i colori e il suono di serie identici a prima, la stessa corsa al 50, al 100 e al 200 per cento, il tempo al rallentatore messo da parte. Per lo spettacolo: la corsa identica con e senza giuria, gli stessi punti a rifarla uguale, un salto rifatto dopo una rimessa che non paga due volte, il girare in tondo che non rende, i punti di un listino cambiato tenuti in disparte. Per la scuola: il maestro prende almeno l'argento in tutte le lezioni, quindi ciò che si chiede si può fare; il voto in gioco è quello del banco; una lezione non tocca né primati né registro né le impostazioni di chi gioca; al rallentatore il voto non si segna; gli errori delle lezioni di una mod dicono riga e motivo. Per i salvataggi: un disco che si riempie a metà lascia intatto il file di prima, una riga rovinata non porta via le altre e resta nel file, una pista con gli spazi nel nome ritrova il suo tempo, i conti vuoti si rifanno dalle corse, due giochi non tengono la stessa cartella, due fotografie non hanno mai lo stesso nome.

Il pilota automatico, con la stessa fisica di chi gioca, ha provato ogni auto su ogni pista con i danni reali accesi: 451 arrivi su 451, 433 senza un errore (24/12/2026). Prima del telaio vivo erano 449: un'auto che affonda e rimbalza perdona meno, e tre errori su quattro sono su rampe e viadotti, e dieci su ventiquattro sono della 911. Coi soli tasti tutte le auto finiscono la pista d'esempio. I sei avversari, sulle stesse prove: 2706 arrivi su 2706, 2603 senza un errore; in 330 gare a due sono arrivati sempre. Tabelle in [docs/00_VISIONE.md](docs/00_VISIONE.md#collaudo).

`engine/build/banco` misura; `engine/build/foto` scatta fotografie senza finestra.

| | |
|---|---|
| `banco prestazioni` | accelerazione, velocità massima, frenata e tenuta contro i valori pubblicati |
| `banco tutte COUN` | il pilota di base su tutte le piste |
| `banco rivali COUN DEFAULT` | i sei avversari da soli, stessa auto: tempi ed errori (`tutte` al posto della pista per tutte e 41) |
| `banco duello DEFAULT COUN HW` | una gara a due: contatti, sorpassi, distacco |
| `banco torneo` | tutti e sei su molte auto e piste, con il riepilogo |
| `banco telaio COUN` | rollio, beccheggio, sottosterzo, forza alle mani, comportamento sui tre fondi, caduta da un metro |
| `banco assetto COUN pronti` | gli assetti pronti contro la serie; al posto di `pronti` si può scrivere `barra_ant=20 finale=-4` |
| `banco voci COUN` | ogni voce dell'assetto al minimo e al massimo: che cosa cambia |
| `banco nastri COUN`, `banco nastri LANC SV` | registra una corsa per pista, da soli o in due, e controlla che rifatta torni identica |
| `banco cronaca COUN`, `banco cronaca LANC SV` | una corsa per pista con qualche errore: minimo e massimo di ogni misura, e gli obiettivi che ne vengono |
| `banco campionati [CHIAVE]`, `banco tempi [PISTA]` | i sei avversari corrono un campionato intero; i tempi delle classifiche |
| `banco replay FILE` | legge un `.replay`, lo rifà e dice se torna |
| `banco danni COUN` | che cosa si rompe a 15, 30 e 45 km/h, da sei direzioni |
| `banco maldestri tutte 14` | un pilota che sbaglia apposta: guasti, rimesse e tempo in officina |
| `banco tastiera DEFAULT`, `banco note DEFAULT COUN` | la guida coi soli tasti, le note del navigatore |

## File originali

Le piste e gli altri file di *Stunts* appartengono ai loro proprietari. Qui non ce n'è nessuno: né nel repository, né nei pacchetti, né nei replay, che di una pista del 1990 portano soltanto il nome e un'impronta. Auto, piste, grafica, ritratti, testi, caratteri e suoni sono nuovi; dell'originale restano i nomi dei sei avversari, la tabella delle loro velocità e il formato dei file `.TRK`.

*Stunts* è un gioco di Distinctive Software pubblicato da Brøderbund e Mindscape nel 1990. Questo progetto è indipendente e non è affiliato a loro né alle case automobilistiche nominate.

### Il progetto precedente

Fino a dicembre 2026 qui c'era un compagno per il gioco DOS, scritto in Python, che girava accanto a DOSBox. È conservato intero nel ramo [`dos-companion`](https://github.com/Indr1d-C0ld/Stunts-Redux/tree/dos-companion).

## English

**Stunts Redux is a stunt driving simulator in 256-colour pixel art**, inspired by *Stunts* (1990) and written from scratch in C++20 and SDL3. You do not need the original game, and none of its files are included.

- **Eleven cars, simulated part by part**: suspension, tyres, turbo lag, gearbox, brakes, aerodynamics, chassis flex and 41 to 50 breakable parts each. Every car has its own body, cockpit, sound and weak spots.
- **Six rivals on the same physics as you.** No rubber band, no made-up times: the leaderboards come from 3762 races that were actually driven.
- **Sixteen tracks** in five settings, with jumps, loops, corkscrews, pipes, dirt and ice, plus a full track editor.
- **Nineteen championships**: eight run on the included tracks, eleven need the original 1990 track files.
- **A show to put on**: judges recognise ten kinds of stunt and score them live. Different figures in a row raise a multiplier up to ×5, a crash loses the chain, every car has a speciality of its own, and each track, including the ones you build, has four medals.
- **A stunt driving school**: 36 short lessons in seven chapters, each with a chosen car, one of sixteen purpose-built short tracks, clear requirements and four medals. Press `M` and the instructor shows you how, in the same car with the same physics.
- Replays and ghosts, setups, paint shop, damage, weather, time of day, a living trackside, telemetry, 729 achievements, gamepad profiles and an open, data-only mod platform.
- **Granular settings**: screen fill (in proportion, stretched, whole multiples), separate volumes, 29 remappable actions, each instrument on or off, field of view, colour-blind help, and **game speed** from half to double. Slow-motion times are kept apart from real records.
- **Study the game from inside**: every data file can be read in the Mods screen, next to its own guide page, and copied into a mod.

| | |
|---|---|
| ![The championship newspaper in English](docs/immagini/campionato_inglese.png) | ![The settings in English](docs/immagini/impostazioni_inglese.png) |

**Install.** Get the package for your system from the [latest release](https://github.com/Indr1d-C0ld/Stunts-Redux/releases/latest). On Windows 10 or 11, extract the whole zip and open `stunts.exe`; it is not code-signed, so SmartScreen may warn you the first time. On Debian 13, run `sudo apt install ./stunts-redux_1.3.1_amd64.deb`. On other x86-64 Linux systems (glibc 2.38 or later), extract the tar.gz and run `./stunts`.

**Switch to English.** The game starts in Italian. From the main menu choose *Impostazioni*, press Page Up to reach the last page (*Gioco*), go down to *Lingua* and press the right arrow: the translation covers the whole game and is remembered.

**Drive.** Arrow keys to steer, accelerate and brake; Space for the handbrake; R to get back on the road; C to change view; G for damage and telemetry; P to pause; F10 changes how the picture fills the screen, F11 is full screen, F12 takes a photo, `[` and `]` change the game speed. Gamepads work out of the box.

**Own the 1990 game?** Copy its `.TRK` files into the `piste_1990` folder that the game creates next to your records (`%APPDATA%\melchior\stunts` on Windows, `~/.local/share/melchior/stunts` on Linux).

**Your data is safe.** Times, tracks, setups and replays live in that folder, and copying it is all a backup takes. Every file is written next to the old one and replaces it only once it is safely on disk, so a full disk or a crash does not wipe your records. A damaged line does not take the others with it. Photos carry their date and time and never overwrite each other. If the game is already open, a second copy says so and offers to close or to play without saving.

**Build.** See [Compilare](#compilare): install CMake, Ninja, a C++20 compiler and SDL3, then run `./gioca.sh`.

## Licenza

[GPL-3.0](LICENSE). toml++ e doctest sono sotto licenza MIT, SDL3 sotto licenza zlib.
