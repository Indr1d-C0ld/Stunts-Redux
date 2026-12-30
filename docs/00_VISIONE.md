# Visione

Un simulatore di guida acrobatica nato da *Stunts* (DSI, 1990): le stesse undici auto, le stesse piste, le stesse acrobazie, gli stessi sei rivali, ma con una fisica vera sotto una grafica a 256 colori molto curata.

**Realistico, non frustrante.** Gli aiuti semplificano i comandi e l'informazione, mai la fisica. Se un'acrobazia non riesce, si corregge la strada (come farebbe chi la costruisce) o l'assetto dell'auto (come farebbe una squadra), non le leggi del moto.

## Da dove si parte

| Cosa c'era | Giudizio | Uso |
|---|---|---|
| `analisi/` (non pubblicata: contiene file del 1990): 44 fasi di reverse engineering dell'originale | solida, riproducibile, con somme di controllo | riferimento per formati, geometrie, scale e regole |
| `analisi/dos/`: file originali scompattati, 41 piste TRK | completi | le piste si leggono così come sono |
| il gioco avviato con l'altro modello (cartella Codex e Stunts-Redux) | un'interfaccia a 320×200 attorno a DOSBox, con la fisica a 16 bit e 20 Hz del 1990 | non è una strada verso un simulatore: motore nuovo, nessun codice ripreso |

## Motore

- C++20 e SDL3. 960×540, 16:9, 256 colori. Rasterizzatore software proprio, a fasce, su più thread.
- `engine/nucleo`: fisica e regole, senza grafica né SDL. Passo fisso di 1/480 s: stessi comandi, stessa corsa. Il solo caso è negli errori degli avversari e viene da un seme: stesso seme, stesso duello.
- `engine/grafica`: tavolozze, trame, scena, carrozzerie, abitacoli, regia. Legge la gara e non la modifica mai.
- `engine/piattaforma`: finestra, sintesi del suono, uscita audio.
- `engine/app`: il gioco, il banco prove, le fotografie senza finestra.

### Fisica del veicolo
Una scocca a sei gradi di libertà su quattro ruote con una massa propria, ognuna fra la molla della sospensione e quella della gomma: per questo saltellano, perdono contatto e si guida anche a testa in giù. Campanatura, convergenza, centri di rollio, anti-affondamento e cedevolezza sono di ogni auto; il telaio si torce; lo sterzo ha una scatola che insegue le mani e la forza delle gomme che torna indietro; il fondo ha una ruvidità vera. Tutto ciò che si vede muovere, dal volante ai bracci della March al cofano allentato, legge questi valori: niente è animato a parte. Dati e misure in [ricerca/05_telaio_e_sospensioni.md](ricerca/05_telaio_e_sospensioni.md).

Gomma con scorrimento combinato, picco, calo oltre il picco, sensibilità al carico e carcassa che si deforma. Curva di coppia, turbo con ritardo, frizione, cambio, differenziali, trazione posteriore o integrale, freni che si scaldano e perdono efficacia, aerodinamica per asse. I tamponi di fine corsa assorbono più di metà del colpo, come il poliuretano vero, e la frizione automatica lascia passare in prima solo la coppia che le gomme reggono. L'effetto suolo di prototipi e monoposto sparisce quando le ruote si staccano.

### Le undici auto
Dati veri, con le fonti in [ricerca/01_undici_auto.md](ricerca/01_undici_auto.md). Alcune schede del 1990 erano sbagliate (la Jaguar XJR-9 era un V12, non un sei cilindri turbo). Dove manca una fonte il valore è segnato `[S]` (stimato) o `[C]` (calcolato) nel file dell'auto.

| | 0–100 misurato (pubblicato) | Vmax misurata (pubblicata) |
|---|---|---|
| Honda NSX | 6,3 (5,8) s | 277 (270) km/h |
| Audi Sport quattro | 5,4 (4,9) | 253 (250) |
| Lamborghini Countach 25° Anniversario | 5,4 (4,9) | 295 (295) |
| Ferrari 288 GTO | 5,7 (4,9) | 303 (305) |
| Jaguar XJR-9 | 2,8 (3,1) | 311 (316) |
| Lancia Delta integrale | 6,9 (6,6) | 219 (220) |
| Lamborghini LM002 | 9,5 (8,3) | 203 (201) |
| Porsche 962 | 3,0 (3,1) | 337 (338) |
| Porsche 911 Carrera 4 | 6,5 (5,7) | 263 (260) |
| March-Porsche Indy | 2,9 (3,1) | 299 (302) |
| Corvette ZR-1 | 5,7 (5,1) | 289 (283) |

Lo 0–100 delle stradali è più lento di 0,3–1,2 s: le partenze pubblicate sono fatte da collaudatori che maltrattano la frizione. È il primo punto da affinare.

**Assetto da acrobazie.** XJR-9, 962 e March da gara hanno 5–7 cm di escursione e il fondo a 5 cm da terra: nell'avvitamento restavano su due ruote. Qui hanno più luce, più corsa, molle e barre più morbide, come farebbe una squadra vera. La LM002 ha barre, molle e ammortizzatori più rigidi, perché in sopraelevata si ribaltava e dopo i salti rimbalzava sul muso; altezza e baricentro restano i suoi. I valori di partenza sono annotati accanto a quelli nuovi.

### L'assetto

**Una scheda sola.** L'assetto non aggiunge regole alla fisica: trasforma la scheda dell'auto in un'altra scheda, e tutto il resto (fisica, danni, disegno) legge quella. Senza modifiche la scheda è quella di prima, bit per bit.

**Niente è gratis.** Ogni assetto pronto deve guadagnare qualcosa e perdere qualcos'altro in una misura vera: lo controlla una prova. Se sembra che non perda niente, manca una misura.

**Mai lo stesso catalogo.** I campi cambiano per tipo d'auto e per modello, e ogni auto ha da due a quattro cose che le altre non hanno.

**I confronti restano onesti.** Chi tocca una vite corre in un'altra classifica. Rivali, tempi dell'autore e collaudi del cantiere usano l'auto di serie.

### Il pilota
Dal posto di guida si vedono mani, guanti, polsi e maniche, modellati come il resto: dita chiuse sulla corona, pollice sulla razza, cuciture e nocche. Le braccia seguono il volante, la destra va davvero alla leva, e i colpi le scuotono. Ogni auto ha i suoi guanti: pelle marrone sulla Countach e sulla LM002, nera sulla NSX, tuta e guanti ignifughi sulle auto da corsa. Girando la testa si vede la portiera di quell'auto, con montanti, specchietto e sedile accanto: materiali e misure stanno nella riga `fianco` del cruscotto.

### Danni
Da 41 a 50 parti per auto, ognuna con materiale o posto e resistenza suoi. L'energia dissipata nell'urto schiaccia la struttura secondo la legge di Campbell; ciò che lo schiacciamento raggiunge si rompe, e ogni guasto entra nella fisica: coppia, marce, sterzo, molle, freni, aderenza, aria. A questo si aggiungono calore, perdite, usura e botte alle ruote. L'auto disegnata si piega negli stessi punti e della stessa misura. Un'auto intatta corre identica, bit per bit, con i danni accesi o spenti. Metodo, tabelle e fonti in [ricerca/03_danni.md](ricerca/03_danni.md).

## Gli avversari

I sei del 1990, nello stesso ordine di forza. Regola: **nessun elastico**. L'avversario non riceve spinta quando resta indietro né un freno quando scappa, ha la fisica, le rimesse e le penalità di chi gioca. Per una gara più facile si sceglie un pilota più debole o gli si dà un'auto più lenta.

Il carattere sta in `data/piloti/*.toml`: la tabella originale delle velocità dice quanto osa in ogni tipo di curva e su ogni fondo; cinque numeri nostri dicono quanta aderenza chiede alle gomme, quanto sbaglia, quanto tarda al via, quanto si appoggia e quanto difende la posizione. Il metodo e il confronto con i tempi dell'originale sono in [ricerca/02_sei_piloti.md](ricerca/02_sei_piloti.md).

Giro della morte, tubo, avvitamento e slalom sono larghi per un'auto: chi segue si accoda, lasciandosi più spazio prima di quelli che chiedono slancio, anche se si era già affacciato di lato per sorpassare. Chi si ferma lì non fa da tappo.

## Scala e geometria

Un'unità dell'originale vale 0,061 m: cella 62,45 m, strada larga 14,64 m. Il rilievo è dimezzato (un piano = 13,72 m), altrimenti nessuna auto vera reggerebbe gli atterraggi.

Le piste sono quelle originali, cella per cella. Cambia solo la forma fine degli elementi, dove la fisica lo chiede:

- **Rampe libere → trampolini**, con gli ultimi 11 m concavi. Senza, le ruote davanti lasciano il bordo per prime e l'auto parte in picchiata. L'invito c'è solo nel verso di marcia: dall'altra parte sarebbe un gradino.
- **Atterraggi allungati di 30 m** incontro a chi salta, solo dove il percorso salta davvero: il vuoto di una cella scende da 62 a 32 m, circa 90 km/h invece di 130. Se di là c'è una rampa che scende, prolunga e rampa diventano una sola pista d'atterraggio inclinata: lasciando il bordo l'auto ruota verso il muso, e in discesa si posa invece di rimbalzare.
- **Salti incrociati.** Dove due salti si incrociano, l'atterraggio dell'uno passa sul fianco dell'altro: in 12 punti restava un gradino di 29–44 cm. Ora le due piste d'atterraggio si raccordano e il gradino non c'è più.
- **Sponde e piloni si fermano dove passa un'altra strada.** Gli autori delle piste incrociavano due viadotti alla stessa quota, o facevano correre una strada sotto un salto: nell'originale sponde e piloni non si urtavano. Qui la sponda si apre all'incrocio e il pilone non si pianta sulla carreggiata. Una prova controlla che la linea di guida sia libera su tutte le piste.
- **Giro della morte** alto 28 m a raggio variabile, con lo scarto fra salita e discesa preso sul piano, e bordi rialzati a gronda che riportano le ruote al centro. Finestra per la Countach: 91–128 km/h.
- **Avvitamento** disegnato come una montagna russa: a ogni punto la strada è perpendicolare alla forza che sente chi passa. È alto 17,5 m e pensato per chi arriva piano, perché spesso sta subito dopo un tornante: 7 m di rincorsa piana a ogni capo e velocità di progetto 75 km/h (erano 104). Il navigatore consiglia da 49–69 a 81–90 km/h secondo l'auto; alle auto da corsa non chiede un minimo.
- **Raccordi sopraelevati lisci.** Dove la strada si torce, un riquadro largo quanto lei non è piano: tagliato in due triangoli faceva onde alte fino a 12 cm, che alzavano una ruota alla LM002. Ora la superficie è divisa in strisce finché l'onda resta sotto i 6 mm. L'avvitamento no: è messo a punto coi riquadri interi.
- **Tubo ostruito**: per passare accanto al blocco si sale sulla parete fino a 63° (erano 77°) e poi si scende, con una curva calcolata sull'ingombro del blocco. A 77° la LM002 si rovesciava.
- **Tratti stretti e atterraggi**: la traiettoria si stringe e si riapre ad arco, senza spigoli, anche sulle rampe e dopo i salti. Con lo spigolo, dal tornante prima dell'avvitamento si usciva a 34 km/h.
- **Ghiaccio e neve** battuti e sabbiati, in proporzione a quello che ogni auto può fare.

## Velocità consigliata

Il navigatore e i piloti usano lo stesso calcolo, fatto sull'auto e sulla strada. Tre casi contano soprattutto per le auto alte e pesanti:

- **In cima ai dossi le ruote sono leggere** e frenano poco: la frenata va finita prima. Contandola piena, Skid Vicious arrivava lungo alla curva dopo la discesa.
- **In sopraelevata** la strada stessa porta l'auto in curva: nessuno è più costretto a passo d'uomo. Un pilota prudente con la LM002 ci scendeva a 29 km/h, e a quella velocità scivolava in basso.
- **Chi si ribalta facilmente**, cioè chi ha il baricentro alto rispetto alla carreggiata, tiene più margine nelle curve in quota e in sopraelevata.

## Sterzo nell'avvitamento

A testa in giù la strada gira di 360° in circa 110 m: con uno sterzo tutto o niente la si perde anche alla velocità giusta. Con lo sterzo assistito (F9) le mani seguono la strada da 6 m prima dell'ingresso fino all'uscita, e chi gioca sceglie solo se stare 1,2 m più a destra o più a sinistra. Gas, freno, aderenza e peso restano veri: a 60 km/h, senza dare gas in salita, si cade lo stesso. Fuori dall'avvitamento l'aiuto non tocca nulla. Vale per tasti e gamepad; gli avversari non lo usano.

## Guida coi tasti

I tasti sono tutto o niente: volante e pedali si muovono come li muoverebbe una persona. Il filtro non sa nulla dell'auto né della strada. È misurato: un pilota che può solo premere frecce, con 100 ms di riflessi, finisce la pista d'esempio con tutte le auto. Restano duri gli slalom e il tubo ostruito, soprattutto con le auto più veloci: lì bisogna frenare prima, o usare un gamepad.

## Gamepad

La levetta passa per zona morta, fondo corsa e curva, poi per una prontezza massima: il volante non può girare più in fretta di quanto farebbero due braccia. La fisica non sa se i comandi vengono da un gamepad o dai tasti. Codici, formati e fonti in [ricerca/04_gamepad_e_piste.md](ricerca/04_gamepad_e_piste.md).

## Il cantiere

**Una pista resta una pista del 1990.** Stesse 900 celle, stessi codici: tutto ciò che si costruisce si apre anche nell'originale. Il resto (titolo, autore, note, tempo) sta in un file accanto, mai dentro il TRK.

**Il giudice è la fisica.** Il controllo non segue regole a tavolino: costruisce la geometria della pista e traccia il giro con lo stesso codice della gara. Il collaudo la fa guidare alle undici auto vere. Se un'acrobazia non riesce lo si vede lì, e si cambia la strada.

**Niente si perde.** Le originali si leggono soltanto; sovrascrivere e cancellare passano dal cestino; la bozza si salva da sola ogni venti secondi. I primati valgono per quella strada: se cambia, si ricomincia.

## Collaudo

`banco tutte <auto>` fa guidare il computer su tutte le piste, con gli stessi comandi e la stessa fisica di chi gioca. Al 24/12/2026, con il telaio vivo e i danni reali accesi (fra parentesi, con la fisica di prima, che aveva ruote senza peso e strade lisce):

| Auto | Arrivi su 41 | Piste senza errori |
|---|---|---|
| Jaguar XJR-9 | 41 | 41 (41) |
| Porsche 962 | 41 | 41 (41) |
| March-Porsche Indy | 41 | 41 (41) |
| Corvette ZR-1 | 41 | 41 (41) |
| Audi Sport quattro | 41 | 40 (41) |
| Lamborghini LM002 | 41 | 40 (41) |
| Honda NSX | 41 | 39 (41) |
| Lamborghini Countach 25° Anniversario | 41 | 39 (41) |
| Ferrari 288 GTO | 41 | 39 (40) |
| Lancia Delta integrale | 41 | 39 (40) |
| Porsche 911 Carrera 4 | 41 | 33 (41) |

In tutto 451 arrivi su 451, 433 giri puliti (erano 449) e 24 rimesse. Un'auto che affonda, rimbalza e balla sulle molle perdona meno: 18 errori su 24 sono su rampe e viadotti, intorno a un salto. La 911 ne fa 10 da sola: col motore dietro atterra di muso e rimbalza sulle ruote davanti. Su HELL3 la LM002 esce da due tornanti a 24 km/h e in 200 metri non raggiunge la velocità che serve al salto dopo.

I 64 avvitamenti delle 41 piste, provati uno per uno con le undici auto:

| Cadute su circa 700 passaggi | strada di prima | strada nuova |
|---|---:|---:|
| volante analogico | 140 | 6 |
| soli tasti, con lo sterzo assistito | 209 | 83 |
| soli tasti, senza | 313 | 271 |

La tabella è di prima del telaio vivo. Rifatta il 24/12/2026 su una pista ogni tre, 330 passaggi, con la fisica di prima e con quella nuova: volante 7 e 8 cadute, tasti con l'aiuto 27 e 34, tasti senza aiuto 233 e 288. Lo sterzo che ora insegue le mani con un piccolo ritardo si sente soprattutto senza l'aiuto.

Coi tasti servono tutte e due le cose, la strada e l'aiuto: con F9 spento l'avvitamento resta difficile quasi come prima. Più di metà delle cadute coi tasti e l'aiuto, in una misura precedente 50 su 93, non arriva nemmeno all'avvitamento: sbaglia la curva prima.

Dopo tre errori nello stesso punto si riparte oltre l'ostacolo, con penalità doppia.

**Avversari.** Gli stessi controlli per i sei piloti (`banco rivali <auto> tutte`, `banco torneo`):

- da soli, ogni pilota con ogni auto su ogni pista: 2706 arrivi su 2706, 2603 senza un errore, 127 rimesse in 34.000 km, una ogni 270 (con la fisica di prima erano 2687 e 25). Nessun punto si ripete più di due volte. Con la LM002 sono 242 su 246;
- in due, 330 sfide contro il pilota di base su cinque piste, con i danni reali accesi: 330 arrivi, 18 rimesse, 43 tamponamenti causati dall'avversario, il più forte dei contatti da 6,4 m/s (con la fisica di prima: 330, 18, 43 e 13,3 m/s).

Le gare a due hanno scoperto due difetti di guida, tutti e due nell'avvitamento. In coda l'avversario frenava in salita per tenere la distanza, e cadeva: ora lo spazio se lo lascia prima di entrare. Però non lo faceva se si era affacciato di lato per sorpassare, e si ritrovava dentro a cinque metri: ora lo fa anche allora. In 264 gare sulla pista d'esempio, sei piloti con undici auto, non è più caduto nessuno.

## Tappe

1. **Fatto.** Nucleo, 41 piste, undici auto, grafica, abitacoli, suono, menu, tempi.
2. **Fatto.** Avversari veri: i sei rivali dell'originale con la stessa fisica del giocatore, ognuno con il suo carattere; contatti, scia, ritratti, radio, conto delle sfide.
3. **Fatto.** Replay e fantasma: ogni gara si registra da sola e si rivede da otto telecamere, compreso un regista automatico, con segnalibri e velocità da un ottavo a otto volte; la corsa migliore corre accanto in trasparenza; da un replay si può riprendere a guidare; file `.replay` da scambiare. Dettagli: [07_replay_e_fantasma.md](ricerca/07_replay_e_fantasma.md).
4. **Fatto.** Danni: parti di carrozzeria e organi meccanici diversi per ogni auto, guasti che cambiano la guida, officina, rapporto in gioco, quattro livelli.
5. **Fatto.** Cantiere: l'editor di piste, con salvataggio, esportazione, importazione e codici da scambiare; i TRK si aprono anche con l'originale.
6. **Fatto, da confermare col Muta in mano.** Gamepad: dodici profili, riconoscimento, schemi, taratura, vibrazione.
7. **Fatto.** Mod, piattaforma aperta: auto, carrozzerie, cruscotti, piloti, piste, stampi, gamepad, scenari, testi e caratteri. Installazione trascinando un file, ordine e conflitti, controllo con file, riga e motivo, primati separati, pacchi da scambiare, quattro mod d'esempio. Solo dati, niente codice. Guida: [MOD.md](MOD.md).
8. **Fatto.** Tempo e ora: cinque ore, dieci tempi, fari, pozze e acquaplaning, neve, gomme adatte, primati separati, strisciate sull'asfalto. Dettagli: [09_tempo_e_ora.md](ricerca/09_tempo_e_ora.md).
9. **Fatto.** Campionato e classifiche per pista, per auto e generale: undici campionati, quelli costruiti da chi gioca e dalle mod, sette in gara con tempi tutti guidati, giornale, trofei, albo d'oro. Dettagli: [10_campionato.md](ricerca/10_campionato.md).
10. **Fatto.** Obiettivi, registri e statistiche: 729 obiettivi, ognuno con la sua icona, notizia e fanfara in gioco; ogni corsa nel registro con la telemetria ogni 10 metri, da confrontare col primato; dieci pagine di statistiche; le mod possono aggiungerne. Dettagli: [08_registro_e_obiettivi.md](ricerca/08_registro_e_obiettivi.md).
11. **Fatto.** Telaio vivo: ruote con il loro peso, geometria delle sospensioni, sterzo, torsione, fondo ruvido, pannelli che sbattono, telemetria in gara e scheda nel garage. Dettagli: [05_telaio_e_sospensioni.md](ricerca/05_telaio_e_sospensioni.md).
12. **Fatto.** Assetto regolabile nel garage: voci e campi diversi per ogni auto, scelte che ha solo lei, tre assetti pronti a testa, capomeccanico, misure prese dal vivo, file da scambiare, primati separati. Dettagli: [06_assetto.md](ricerca/06_assetto.md).
13. **Fatto.** Undici carrozzerie ridisegnate sulle foto delle auto vere (la March a memoria di misure, senza foto), con il modellatore nuovo: parafanghi, curve, labbri, fughe incise, cerchi profondi, vetri trasparenti, interni, pilota, targhe. Rifatte anche le miniature delle icone.
14. **Fatto.** Personalizzazione, solo estetica: tinte di fabbrica e proprie, sette finiture, 63 livree, numeri, cerchi, targa, vetri, interni, accessori propri di ogni auto, 54 vesti pronte, vesti da salvare e scambiare; livree per i sei avversari; 51 obiettivi; le mod possono portare le loro. Non tocca fisica né primati.
15. **Fatto.** La vita attorno alla pista: pubblico, commissari, 29 specie di animali, dieci mezzi e sei velivoli, diversi nei cinque scenari; reagiscono a come si guida, al tempo e all'ora; taccuino con 35 abitanti, 58 obiettivi, suoni. Solo da vedere e da sentire: la fisica e i primati non cambiano. Dettagli: [11_vita_attorno_alla_pista.md](ricerca/11_vita_attorno_alla_pista.md).
16. **Fatto.** Interni rifatti: undici plance con architettura, materiali, linee, volante e strumenti propri; portiere, sedili e finestrini con le stesse curve; spie che si accendono davvero. Dettagli: [12_interni.md](ricerca/12_interni.md).
17. **Fatto.** Il gioco basta a sé stesso e si può distribuire: sedici piste nostre, otto campionati che usano solo quelle, i TRK del 1990 facoltativi nella cartella `piste_1990`; versione per Windows; pacchetti per Debian, Windows e altri Linux (`tools/pacchetto.sh`).
18. **Fatto.** Impostazioni in sei pagine, con un volume per ogni famiglia di suoni e 29 azioni riassegnabili; l'immagine riempie la finestra; velocità di gioco da 50 a 200%, con gli stessi passi di fisica e i tempi al rallentatore messi da parte; mod con opzioni, gruppi, ricerca, cestino e lo studio dei file del gioco dal gioco, con una pagina di guida per ogni genere.
19. **Fatto.** Lo spettacolo: una giuria riconosce dieci figure e dà punti, serie con moltiplicatore, una specialità per ogni auto, quattro medaglie calcolate dalla pista, primati a parte, 36 obiettivi, listino aperto alle mod. Non tocca la fisica. Dettagli: [13_spettacolo.md](ricerca/13_spettacolo.md).
20. **Fatto.** La scuola: 36 lezioni in sette capitoli, sedici piste corte fatte apposta, quattro medaglie per lezione, un maestro che le fa vedere con la stessa fisica di chi gioca, gradi, 25 obiettivi, lezioni aperte alle mod. Non tocca fisica, primati né registro. Dettagli: [14_scuola.md](ricerca/14_scuola.md).
21. **Fatto.** I file di chi gioca al sicuro: una funzione sola per scriverli, che controlla ogni passo e lascia intatto ciò che c'era; le righe guaste isolate e conservate, i conti rifatti dalle corse, una cartella per un gioco alla volta, fotografie con giorno e ora.

## Che cosa resta aperto

Dalla revisione del codice del 30/12/2026, dopo la 1.3.1. In ordine di utilità.

1. **Avvisi e diario.** Quando un tempo, un replay, un assetto o una veste non si riesce a salvare, chi gioca non lo sa: serve un avviso a schermo, come per le fotografie, e un piccolo file di diario da allegare a una segnalazione. Il pacchetto per gli altri Linux va compilato con le stesse protezioni di quello per Debian.
2. **Prove per tutti.** 65 prove su 210 vogliono le piste del 1990, comprese quelle sui replay: vanno portate sulle piste nostre, e lanciate da sole a ogni modifica.
3. **Velocità.** Il controllo delle mod con livree va fatto in sottofondo. La fluidità su un processore con quattro core non è mai stata misurata.
4. **Struttura.** La classe `Gioco` tiene insieme 21 schermate: va divisa, una alla volta, dopo aver messo le prove.
5. **Cose minori.** Nomi al posto dei codici delle piste, traduzioni che non dipendano dalla frase italiana, un limite al registro delle corse, nomi di cartelle con `#` e `%`.

Da provare con le mani: un Windows vero, il gamepad Muta, il suono, la difficoltà di campionati e medaglie.
