# Fare una mod

Una mod è una cartella di file di testo e immagini, con una carta d'identità. Può aggiungere o cambiare auto, carrozzerie, cruscotti, piloti, ritratti, piste, stampi per il cantiere, profili di gamepad, colori degli scenari, parole del gioco e caratteri. **Contiene solo dati**: il gioco non esegue mai niente di quello che c'è dentro.

Le quattro mod in `mod/` sono esempi completi, da copiare:

| Cartella | Che cosa mostra |
|---|---|
| `mod/zanzara` | un'auto nuova: scheda, carrozzeria, cruscotto e voce del motore, commentati riga per riga |
| `mod/circolo-dei-colli` | quattro piste, uno stampo, un'avversaria con quattro ritratti; richiede un'altra mod |
| `mod/notte` | i colori dei cinque scenari |
| `mod/english` | la traduzione completa del gioco |

## In cinque minuti

1. Nel gioco: *Mod*, poi `N`. Si sceglie che cosa fare (un'auto, un avversario, una pista, i colori di uno scenario, le parole) e da che cosa partire.
2. Il gioco scrive la mod e apre la sua cartella. I file si cambiano con un editor di testo qualunque.
3. Tornando nella schermata Mod il gioco li ha già riletti. Se c'è un errore la mod si ferma e la schermata dice **file, riga e motivo**: `auto/COUN.toml:23: [massa] totale = -3: deve stare fra 120 e 20000`.
4. Quando funziona, `E` scrive il file `.stuntsmod` da dare agli altri.

Le mod di chi gioca stanno in `~/.local/share/melchior/stunts/mod/`, una cartella per mod. Quelle tolte finiscono in `mod/cestino/`.

## Studiare il gioco

Nella schermata Mod, `Tab` apre *Altro*, e lì c'è **Studia il gioco**: a sinistra i diciassette generi di file, a destra la pagina che li spiega. Con `Invio` si entra in un genere e si leggono i file uno per uno, commenti compresi; con `Invio` su un file lo si copia in una mod nuova o in una propria, dove prende il posto dell'originale.

Le pagine stanno in `data/guida`, e una mod può tradurle o riscriverle: basta un file con lo stesso nome in `guida/`.

Sempre in *Altro*: le **opzioni** della mod scelta, i **gruppi** (insiemi di mod col loro ordine, scritti in `mod/gruppi.txt`), **mostra** e **cerca** (anche con `F`), il **cestino**.

## Installare e ordinare

- **Installare**: trascinare il file `.stuntsmod`, uno `.zip` o la cartella sulla finestra del gioco; oppure `I` nella schermata Mod. Prima di installare si vede che cosa contiene e se è sana. Se c'è già, la nuova versione prende il posto della vecchia, che passa nel cestino.
- **Accendere e spegnere**: `Invio`. Se una mod ne richiede un'altra, si accendono insieme.
- **Ordine**: `PagSu` e `PagGiù`. Se due mod cambiano lo stesso file **vince quella più in basso**; la schermata dice chi copre chi.
- **Se il gioco si interrompe** mentre carica le mod, alla partenza dopo restano tutte ferme, e lo dice. Se si interrompe controllandone una, resta sospesa solo quella. `--senza-mod` parte comunque senza.

**I primati restano onesti.** Un'auto o un pilota cambiati da una mod nella guida, nella massa, nel motore o in quanto si rompono hanno primati e sfide a parte. Colori, carrozzerie, cruscotti, suoni e parole non cambiano la fisica, e i primati restano gli stessi.

**I replay ricordano la mod, non la contengono.** Un `.replay` fatto con un'auto o un pilota di una mod si apre solo con quella mod accesa: altrimenti il gioco dice che cosa manca. Una pista di una mod invece viaggia dentro il file. Se intanto l'auto è cambiata, la corsa si rivede dalla traccia, senza danni. Anche i fantasmi seguono le classi dei primati.

## La carta d'identità: `mod.toml`

```toml
[mod]
id = "zanzara"                  # minuscole, cifre e trattini, da 2 a 32: è anche il nome della cartella
nome = "Zanzara 700"            # fino a 48 lettere
autore = "Melchior"
versione = "1.0"                # numeri e punti
licenza = "GPL-3.0-or-later"    # facoltativa
descrizione = "Un'auto..."      # facoltativa, fino a 600 lettere
formato = 1
gioco = "0.1"                   # facoltativa: la versione del gioco da cui funziona
esclude = ["altra-mod"]         # facoltativo: mod con cui non può stare accesa

[richiede]                      # facoltativo: mod che devono esserci, da quale versione
zanzara = "1.0"
```

### Lasciare una scelta: `[opzioni]`

Una mod può avere fino a 12 opzioni, ognuna con 2–12 voci. Chi la usa le cambia da *Altro*, *Opzioni di questa mod*, e valgono subito.

```toml
[opzioni.luna]                                  # la sigla: minuscole, cifre e trattini
nome = "Luna"
spiega = "Quanto si vede di notte."             # facoltativa, fino a 300 lettere
scelte = ["alta", "piena", "coperta"]
cartelle = ["", "piena", "coperta"]             # una per ogni voce; "" se non aggiunge niente
```

Con la voce «piena» il gioco mette sopra la mod ciò che trova in `varianti/piena/`, che ha la stessa disposizione di una mod: `varianti/piena/scenari/deserto.txt`. La prima voce è quella di partenza. Ogni variante si controlla come il resto, anche se non è scelta. Se cambia la fisica di un'auto, ogni variante ha i suoi primati. L'esempio è `mod/notte`.

Accanto a `mod.toml` può stare `anteprima.bmp`, l'immagine della schermata: BMP a 256 colori, meglio 320 × 180. In cima alla cartella sono ammessi anche file `.md` e `.txt` per chi legge.

## Le cartelle

| File | Che cosa |
|---|---|
| `auto/SIGLA.toml` | la scheda di un'auto |
| `forme/SIGLA.txt` | la carrozzeria |
| `vesti/SIGLA.txt` | tinte, livree, cerchi, accessori e vesti pronte di una carrozzeria |
| `cruscotti/SIGLA.txt` | il posto di guida |
| `piloti/SIGLA.toml` | un avversario |
| `piloti/ritratti/SIGLA_grande.bmp`, `_neutro`, `_lieto`, `_cupo` | il suo volto |
| `piste/NOME.pista`, `piste/NOME.TRK` | piste |
| `stampi/NOME.txt` | pezzi di pista già pronti per il cantiere |
| `gamepad/NOME.txt` | profili di gamepad |
| `scenari/deserto.txt`, `tropicale`, `alpino`, `citta`, `campagna` | colori, luce e cielo |
| `vita/deserto.txt`, `tropicale`, `alpino`, `citta`, `campagna` | chi vive attorno alla pista: pubblico, commissari, animali, mezzi, cielo |
| `spettacolo/listino.txt` | quanto vale ogni acrobazia, e la specialità di ogni auto |
| `scuola/NOME.txt`, `scuola/piste/NOME.TRK` | lezioni della scuola, e piste che si vedono solo lì |
| `testi/NOME.txt` | parole da tradurre o cambiare |
| `obiettivi/NOME.txt` | obiettivi in più |
| `campionati/NOME.txt` | campionati in più |
| `icone/NOME.txt`, `icone/*.bmp` | gli oggetti con cui si disegnano le loro icone |
| `guida/NOME.txt` | le pagine di *Studia il gioco*, tradotte o riscritte |
| `varianti/NOME/…` | ciò che aggiunge una voce delle opzioni |
| `caratteri/NOME.fnt` | i caratteri del gioco, con gli stessi nomi di `data/caratteri` |

Con la sigla di un'auto o di un pilota del gioco se ne prende il posto; con una sigla nuova se ne aggiunge uno. Il modo più semplice di cominciare è copiare il file corrispondente da `data/` o da una delle mod di esempio.

Limiti: 8 MB per file, 64 MB e 2000 file in tutto. Gli altri tipi di file non vengono né caricati né messi nel pacco. I collegamenti simbolici non si seguono.

### Un'auto: `auto/SIGLA.toml`

La sigla è da 1 a 4 maiuscole o cifre, e il file deve chiamarsi allo stesso modo. `mod/zanzara/auto/ZANZ.toml` spiega ogni riga; le sezioni sono:

| Sezione | |
|---|---|
| `[identita]` | sigla, nome, anno, categoria, descrizioni |
| `[attese]` | le prestazioni che si leggono nel garage |
| `[massa]`, `[dimensioni]`, `[aerodinamica]` | kg, metri, coefficienti |
| `[motore]`, `[turbo]` | coppia ai vari giri, limitatore, inerzia, sovralimentazione |
| `[trasmissione]` | rapporti, trazione, differenziali |
| `[gomme]`, `[sospensioni]`, `[freni]`, `[sterzo]` | `rapporto` (giri di volante per giro di ruota) e `servo` (da 0 a 1) in `[sterzo]`; `ritorno` (quanto l'ammortizzatore frena di più in estensione, di solito 1,67) e `digressivo` (quanto si ammorbidisce sulle botte veloci, 0,7) in `[sospensioni]`; `trasverso` in `[motore]`. Tutti facoltativi |
| `[geometria]` | facoltativa: schema delle sospensioni, campanatura, convergenza, centri di rollio, masse non sospese, molla della gomma, torsione del telaio |
| `[aspetto]` | colore: un nome (rosso, bianco, nero, argento, giallo, blu, verde) o `"#rrggbb"`. Con `corpo = "COUN"` o `cruscotto = "COUN"` si usano i disegni di un'altra auto |
| `[gomme]` `bagnato`, `drena` | facoltative: quanta presa resta sull'asfalto bagnato (da 0,2 a 1) e quanti mm d'acqua il battistrada manda via (da 0 a 12). Senza, il gioco le sceglie dal tipo di gomma |
| `[luci]` | facoltativa: `portata` in metri (da 8 a 200), `apertura` in radianti, `quota` dei fari da terra in metri |
| `[suono]` | facoltativa: `accensioni` in gradi di manovella da 0 a 720, `basso` in Hz, `squillo`, `irregolare` |
| `[struttura]`, `[pannelli]`, `[meccanica]`, `[ruote]`, `[liquidi]` | di che cosa è fatta e quanto regge |
| `[assetto]` | facoltativa: che cosa si può regolare nel garage |

Senza `[geometria]` l'auto prende i valori della sua categoria: le mod scritte prima continuano a funzionare. Con `[geometria]` diventa sua. Lo schema (`quadrilateri`, `mcpherson`, `bracci_obliqui`, `multilink`, `semiassi`, `ponte_rigido`) è una descrizione per il garage; come si muove davvero lo dicono i numeri accanto. La Zanzara ha i semiassi oscillanti, e se si alza il piede in curva si sente.

Per vedere che carattere è venuto fuori (rollio, sottosterzo, forza alle mani, quanto balla sulla terra):

```bash
STUNTS_STRATI=$PWD/mod/zanzara engine/build/banco telaio ZANZ
```

Ogni numero ha un campo ammesso, e il gioco dice qual è se si esce. Poi l'auto fa un collaudo breve: deve stare in piedi, partire, frenare e curvare. Per sapere quanto va davvero:

```bash
./gioca.sh --controlla-mod mod/zanzara
```

`ZANZ, misurata (e attesa): 0-100 in 8.6 s (8.6), massima 179 km/h (179)...`

#### Che cosa si può regolare: `[assetto]`

Facoltativa. Senza, l'auto ha nel garage le voci solite della sua categoria. Con questa sezione diventa sua: campi, cose che ha solo lei, assetti già pronti. `ZANZ.toml` ne ha una spiegata riga per riga.

```toml
[assetto]
altezza = [-35, 30]            # quanto in meno e quanto in più della serie, in mm
barra_ant = [-100, 180]        # per cento: -100 vuol dire staccata
barra_post = false             # su quest'auto non si regola
ala_post = { gradi = [-4, 8], cz = -0.02, cx = 0.008 }      # per ogni grado: carico (negativo preme) e resistenza
```

| Voci | Misura |
|---|---|
| `pressione`, `campanatura`, `convergenza`, `altezza`, `molle`, `barra`, `compressione`, `estensione` | bar, gradi, gradi, mm, e per cento le altre. Valgono per davanti e dietro insieme; con `_ant` o `_post` in fondo, per un asse solo |
| `incidenza`, `incrocio` | gradi, per cento di peso spostato |
| `ripartizione`, `freni`, `finale`, `marcia` | punti di frenata davanti, per cento, per cento, per cento di ogni singola marcia |
| `blocco_ant`, `blocco_centro`, `blocco_post` | per cento di bloccaggio |
| `ala_ant`, `ala_post` | gradi, con `cz` e `cx` per grado |
| `turbo`, `benzina` | bar, litri |

Una **scelta** è una cosa che ha solo quest'auto. Da 2 a 8 posizioni, e altrettanti effetti; la prima è quella di serie, con l'effetto vuoto.

```toml
[[assetto.scelta]]
id = "cofano"
nome = "Cofano del motore"
nota = "Tenuto socchiuso da due aste, il motore respira."
posizioni = ["chiuso", "socchiuso"]
effetti = [{}, { raffredda = 1.3, cx = 0.012 }]
```

| Effetti | |
|---|---|
| si moltiplicano | `coppia`, `coppia_alta` (solo da metà giri in su), `finale`, `ammortizzatori`, `ritardo` (del turbo), `limitatore`, `cambiata`, `presa`, `bagnato`, `terra`, `neve`, `erba`, `usura`, `raffredda`, `fondo` |
| si aggiungono | `cx`, `cz_ant`, `cz_post`, `massa` (kg), `drena` (mm) |
| prendono quel valore | `blocco_ant`, `blocco_centro`, `blocco_post` (da 0 a 1; `blocco_centro = 2` è un innesto rigido), `abs` (0 o 1), `fino_a` (km/h: sopra, i blocchi si staccano) |

`da_pioggia = 1` e `da_neve = 1` segnano la posizione che i meccanici montano da soli con quel tempo, se chi gioca non ha già scelto quella voce.

Un **assetto pronto** è un elenco di voci col nome e una riga che dice a che cosa serve. Le scelte si danno col numero della posizione, contando da zero.

```toml
[[assetto.pronto]]
nome = "Cronoscalata"
nota = "Rapporto corto, cofano aperto e niente di inutile a bordo."
voci = { finale = 12, cofano = 1, molle = 20, altezza = -15 }
```

Al massimo 12 scelte e 12 assetti pronti. Una voce che non esiste o fuori campo si rifiuta dicendo la riga. Per vedere se un assetto fa quello che promette:

```bash
STUNTS_STRATI=$PWD/mod/zanzara engine/build/banco assetto ZANZ pronti
```

`banco voci ZANZ` porta ogni voce al minimo e al massimo e scrive che cosa cambia.

Due numeri di altre sezioni servono qui: `pressione` in `[gomme]` (bar a freddo, davanti e dietro) e `pressione` in `[turbo]` (bar). Se mancano, il gioco ne mette di plausibili.

### La carrozzeria: `forme/SIGLA.txt`

Una parola per riga, poi i numeri, in metri. La prima misura è la distanza dal muso.

- **Il volume.** `alto`, `cintura`, `fianco`, `fondo`: altezze da terra viste di lato. `largo`, `largo_cintura`, `largo_tetto`: mezze larghezze. Si scrivono come `distanza:valore`; due valori alla stessa distanza fanno uno spigolo. Servono tutte e sette.
- **Le misure.** `sbalzo` (dal muso all'asse anteriore), `occhi` (distanza, altezza, lato: da dove guarda chi guida), `gomme` (larghezza davanti e dietro), `cerchio` (tipo, razze, chiaro, raggio davanti e dietro; tipi: fori, stella, razze, piena, slick, rete, turbina), e se servono `spigolo`, `archi`, `targa_muso`, `targa_coda`, `ruote_scoperte 1`.
- **Le curve.** Tutte facoltative: senza, le sezioni restano a spigoli.
  - `tondo BASSO [ALTO]`: da 0 a 1, quanto sono tonde fiancata e parte alta.
  - `spalla`: come `alto`, ma sono i centimetri che il dorso del parafango ha in più del cofano accanto.
  - `muso_tondo RIENTRO LUNGHEZZA [ESPONENTE]`, `coda_tondo`: visti dall'alto, quanto gli angoli tornano indietro.
  - `muso_profilo`, `coda_profilo`: si scrivono come `altezza:rientro`, e danno il profilo di paraurti e fascioni.
  - `parafanghi DAVANTI DIETRO LARGHEZZA`: quanto si allargano attorno alle ruote, e su quanto spazio.
  - `incavo DAVANTI DIETRO`: quanto il disco del cerchio sta dentro al bordo.
- **La pittura.** `lato`, `sopra`, `muso`, `coda`: un colore e i punti di una toppa (due punti fanno un rettangolo). `riga_lato` e le altre: colore, spessore e punti.
- **I pezzi.** `prisma COLORE x0 x1` e il profilo visto di lato; `sfera COLORE` con posto e tre raggi, e se serve un settimo numero: 2 è un uovo, 4 e oltre una scatola smussata. Con «di lato» maggiore di zero si fa anche il pezzo gemello dall'altra parte, come per dischi e scarichi. `disco LENTE ORLO s y x raggio avanti su fuori bomba` è un faro o un fanale tondo, coi tre numeri che dicono dove guarda. `scarico COLORE s0 s1 y x raggio` è un terminale cavo.
- **Dentro.** `interno COLORE COLORE`: plancia e porte, poi sedili. `sedili 4` aggiunge la panca dietro. `targa TESTO`: fino a nove fra lettere maiuscole, cifre e trattini; senza, c'è scritto STUNTS. I vetri sono trasparenti: quello che c'è dentro si vede.
- **Le ali che si regolano.** `ala_ant` e `ala_post` si scrivono come `prisma`, ma girano coi gradi scelti nell'assetto.
- **Pezzi che ci sono solo con una scelta.** `[alettone=1]` davanti a una riga la disegna solo se la scelta `alettone` sta sulla posizione 1; `[corpo=0,1]` vale per due posizioni. Esempi: `data/forme/COUN.txt` e `data/forme/JAGU.txt`.
- **I bracci delle sospensioni.** `braccio ASSE s0 x0 y0 s1 x1 y1 grosso`, per le auto a ruote scoperte: `ASSE` è 0 davanti e 1 dietro; per ogni punto si dà distanza dal muso, lato e altezza. Il primo sta sulla scocca, il secondo sul mozzo e si muove con la ruota. Fino a 24. Come esempio c'è `data/forme/PMIN.txt`.

Colori: VERNICE SCURA VETRO NERO LACCA GRIGIO ARGENTO GRIGLIA LAMELLE LAMELLEV RETE FARO STOP FRECCIA RETRO CROMO BIANCO ROSSO BLU AZZURRO GIALLO ORO VIOLA VERDE LEGNO PELLE TARGA FIBRA BUCO LENTE RIFLESSO. FARO, LENTE, STOP e RETRO si accendono.

### Le vesti: `vesti/SIGLA.txt`

Ciò che nel garage si può mettere addosso a un'auto oltre a quello che va bene per tutte. La sigla è quella della carrozzeria (`forme/`). Gli esempi sono in `data/vesti`; con lo stesso nome se ne prende il posto, quindi si parte copiando quello che c'è.

```
tinta blu Notte | #16306c | metallizzata
tinta viola Ametista | #4a2a70 | cangiante | #2060c0
seconda bianco
terza nero
numero_lato 1.70 0.560 0.165
cerchi rete | a rete dei preparatori | rete 14 11.0
livrea nastri | nastri in coda
lato SECONDA 0.05 0.17 4.14 0.17 4.14 0.30 0.05 0.24
fine
accessorio barra | barra sul tetto
posizione quattro fari
prisma NERO 0 0.68 2.12 1.84 2.12 1.88 2.20 1.88 2.20 1.85
posizione due lampeggianti
sfera FRECCIA 2.30 1.90 0.52 0.075 0.070 0.075 3
fine
pronta notte | Notte in città | Blu, barra sul tetto. | tinta=#16306c finitura=metallizzata livrea=sua.nastri pezzo.barra=1 numero=7
```

| Parola | |
|---|---|
| `tinta nome \| #rrggbb \| finitura \| riflesso` | una tinta della casa, al massimo 14. Finiture: `metallizzata perlata cangiante satinata opaca cromata`; il riflesso serve a perlata e cangiante |
| `seconda`, `terza`, `casco`, `tuta` | i colori di partenza della livrea e di chi guida (`casco` ne accetta due) |
| `numero_lato`, `numero_sopra`, `scritta_lato`, `scritta_coda` | dove stanno: distanza dal muso, altezza o lato, grandezza, in metri |
| `senza_targa` | è un'auto da corsa |
| `cerchi sigla \| nome \| tipo razze chiaro` | come `cerchio` nella forma; al massimo 12 |
| `livrea sigla \| nome` ... `fine` | righe di pittura delle forme, coi colori `SECONDA` e `TERZA` in più; al massimo 16 |
| `accessorio sigla \| nome` ... `fine` | una o più `posizione nome`, ognuna coi suoi pezzi; al massimo 8 |
| `pronta sigla \| nome \| nota \| voce=valore ...` | una veste intera; al massimo 16 |

Le voci di una veste sono quelle che il gioco scrive con *Copia come testo*. Ciò che è solo di quell'auto si chiama `sua.SIGLA`; gli accessori `pezzo.SIGLA=1` (la prima posizione), `2`... Nelle scritte `_` vale uno spazio. Un avversario ha la sua veste in `piloti/SIGLA.toml`, nella sezione facoltativa `[veste]`: `voci = "livrea=filetti seconda=rosso numero=6"`; la tinta resta quella dei suoi `colori`.

Il controllo della mod dipinge davvero ogni livrea, cerchio e accessorio, e avverte se una veste pronta chiede cose che l'auto non ha. Una voce sconosciuta in gioco si ignora e resta quella di serie.

### Il cruscotto: `cruscotti/SIGLA.txt`

Lo schermo è 960 × 540. I colori sono una rampa (GRIGIO, ROSSO, ARANCIO, BLU, VERDE, LEGNO, VETRO, VERNICE...) e un tono da 0 a 15.

`quadrante TIPO x y raggio min max passo rosso da a FONDO TACCHE LANCETTA etichetta` è lo strumento a lancetta. Il tipo dice che cosa misura: giri, kmh, turbo, acqua, olio_t, olio_p, benzina, volt, testa. Poi ci sono `digitale`, `barra`, `pannello`, `specchiato`, `orlo`, `bottone`, `griglia`, `radio`, `vite`, `scritta`, `leva`, `volante`, `specchio`, `bordo`, `pilota` (guanti e maniche) e `fianco` (portiera vista di lato). `luce RAMPA livello` è il colore degli strumenti accesi di notte; `tergi N` il numero di tergicristalli.

Per un interno più ricco ci sono i pezzi con cui sono fatte le undici auto. Conviene partire da un file di `data/cruscotti`. Si disegna nell'ordine in cui si scrive: ciò che viene dopo copre.

| Riga | Che cosa |
|---|---|
| `curve N` | quanto sono morbide le linee da qui in poi, da 0 (spigoli) a 1 (tutto raccordato). L'ultimo valore scritto prima di `fianco` vale anche per portiere, sedili e finestrini |
| `solido MATERIALE RAMPA tono smusso tondo x y …` | un pezzo con spessore, bordo smussato e ombra. `incavo` è lo stesso, scavato |
| `cucitura RAMPA tono x y …`, `filo RAMPA tono spessore x y …`, `tubo MATERIALE RAMPA tono raggio x y …` | linee sopra i pezzi |
| `gemello …` | davanti a `solido`, `incavo`, `cucitura`, `filo` o `tubo`: lo ripete specchiato dall'altra parte |
| `strumenti COME` | la ghiera dei `quadrante` che seguono: `nera`, `cromata`, `incassata`, `avvitata`, `nuda` |
| `spia CHE x y RAMPA` | si accende da sola: `olio`, `acqua`, `batteria`, `freno`, `abs`, `slitta`, `riserva`, `turbo`, `cambiata`, `fari` |
| `orologio cifre\|lancette x y raggio` | segna l'ora della corsa |
| `bocchetta RAMPA tono x y largo alto ante`, `bocca RAMPA tono x y raggio` | prese d'aria, rettangolari o tonde |
| `autoradio cassetta\|cifre x y`, `clima cursori\|cifre\|manopole x y`, `serratura x y` | pezzi già pronti |
| `manopola RAMPA tono x y raggio gradi`, `levetta x y 0\|1`, `interruttori x y quanti passo` | comandi |
| `nastro RAMPA tono x y TESTO`, `targhetta RAMPA tono x y largo alto TESTO` | etichette |
| `cambio cuffia\|griglia RAMPA tono` | prima di `leva`: cuffia di pelle o griglia di metallo |
| `mozzo pulsante\|airbag\|imbottito\|nudo raggio RAMPA tono`, `razze forate\|metallo\|nere\|pelle larghezza angolo …` | il centro e le razze del volante, angoli in gradi orari dall'alto |
| `interno PORTIERA INSERTO TETTO RAMPA tono RAMPA tono SEDILE` | materiali visti di lato, colore del tetto, delle cuciture, e sedile: `costine`, `quadri`, `liscio`, `corsa` |
| `portiera COSA …` | `radica`, `manovella`, `alzavetri`, `altoparlante`, `tasca`, `cinghia`, `maniglione` |

I materiali sono `plastica`, `pelle`, `camoscio`, `crespo`, `radica`, `carbonio`, `alluminio`, `vernice`, `tessuto`. A volante dritto le mani coprono circa le zone fra x 320 e 400 e fra x 560 e 640: lì una spia non si vede.

### Un avversario: `piloti/SIGLA.toml`

`[originale]` ha le velocità a cui mira su ogni pezzo di pista, in miglia orarie come nel gioco del 1990; `[guida]` quanto rischia, quanto è costante, quanto reagisce in fretta, quanto si appoggia; `[voci]` le battute. I ritratti sono BMP a 256 colori: 224 × 280 quello grande, 72 × 88 i tre piccoli. Le regole della pista valgono anche per lui: stessa fisica, stesse penalità.

### Piste e stampi

Si fanno nel cantiere: *Esporta la pista* scrive il `.pista`, che è un testo con titolo, autore, note, tempo dell'autore e percorso. Uno stampo si fa con `Ctrl B` su una selezione.

### Gli scenari: `scenari/NOME.txt`

`cielo`, `prato`, `suolo`, `chioma`, `roccia`, `acqua`: da 2 a 16 colori `#rrggbb`, dal buio alla luce. `sole` è la direzione da cui viene la luce (est, altezza, nord); poi `ambiente`, `diretta`, `visibilita` in metri, `nubi` da 0 a 2, `stelle` da 0 a 1, `astro sole` o `astro luna`, `nome`. Ciò che non si scrive resta com'è: una mod può cambiare solo il cielo e un'altra, sopra, solo il prato.

### La vita attorno alla pista: `vita/NOME.txt`

Un file per scenario: `deserto`, `tropicale`, `alpino`, `citta`, `campagna`. Una riga per cosa, in qualunque ordine; `#` comincia un commento. Il file della mod prende il posto di quello del gioco per intero: conviene partire da una copia (*Mod*, *Crea*, *Chi vive in uno scenario*).

```
folla 0.95
veste contadina peso=3 alto=1.63 cappello=foulard:rosso:9:fiori:grigio:14 sopra=maglietta:grigio:13 sotto=gonna:blu:7 scarpe=legno:5 porta=binocolo
commissario ufficiale cappello=berretto:arancio:9 sopra=gilet:arancio:9:fasce:grigio:15 sotto=pantaloni:blu:4
barriera balla balla cassette
roba ombrellone tenda falo@notte
mezzo trattore 2 lavora
animale mucca 3 3 6
stormo rondine 5 3 7 giorno
cielo mongolfiera 4
suono uccelli 0.8
```

| Riga | Che cosa |
|---|---|
| `folla N` | quanto pubblico, da 0 a 3; 1 è il normale |
| `veste NOME …` | un modo di vestirsi, almeno uno e al più 24. `peso` dice quanto è frequente, `alto` la statura in metri (da 0.8 a 2.1) |
| `commissario NOME …` | la divisa di chi tiene le bandiere, scritta come una `veste` |
| `barriera COSA …` | che cosa sta fra il pubblico e la strada; chi è scritto due volte capita più spesso |
| `roba COSA …` | che cosa sta sparso fra la gente, anche `cosa@giorno` o `cosa@notte` |
| `mezzo CHIAVE N [lavora]` | N mezzi, da 0 a 12; con `lavora` si muovono nei campi invece di stare fermi |
| `animale CHIAVE BRANCHI DA A [quando]` | branchi (fino a 20), da quanti a quanti capi (da 1 a 20); `quando` è `sempre`, `giorno` o `notte`. Sulle piste lunghe i branchi crescono da soli |
| `stormo CHIAVE …` | come `animale`, ma in volo: solo per chi vola |
| `cielo CHIAVE N` | N velivoli, da 0 a 12 |
| `suono CHIAVE N` | `uccelli`, `cicale`, `grilli`, `mare`, `citta`, `vento`, da 0 a 1 |

- **Colori**: `rampa:tono`, oppure `rampa:tono:motivo:rampa:tono`; il tono va da 0 a 15. Rampe: `grigio`, `rosso`, `arancio`, `blu`, `verde`, `legno`, `cemento`, `vetro`, `rosa`, `prato`, `suolo`, `chioma`, `roccia`; `tifo` è il colore dell'auto di chi gioca. Motivi: `tinta`, `righe`, `bande`, `scacchi`, `fiori`, `fasce`, `macchie`, `spicchi`, `lana`, `stelle`.
- **Cappello**: `niente`, `berretto`, `paglia`, `cowboy`, `lana`, `coppola`, `tirolese`, `elmetto`, `fascia`, `foulard`. **Sopra**: `canotta`, `maglietta`, `camicia`, `giacca`, `cappotto`, `poncho`, `gilet`. **Sotto**: `pantaloni`, `corti`, `gonna`. **Porta**: `niente`, `binocolo`, `macchina`, `bandiera`, `cartello`, `ombrello`, `tromba`, `palloncino`, `bibita`.
- **Cose**: `transenna`, `balla`, `gomme`, `cono`, `cassette`, `bidone`, `ombrellone`, `sdraio`, `tenda`, `striscione`, `faro`, `falo`.
- **Mezzi**: `ambulanza`, `autopompa`, `attrezzi`, `tv`, `gelati`, `pickup`, `corriera`, `taxi`, `trattore`, `roulotte`.
- **Animali**: `cavallo`, `bufalo`, `coyote`, `lepre`, `corridore`, `avvoltoio`, `fenicottero`, `gabbiano`, `ara`, `tartaruga`, `iguana`, `delfino`, `stambecco`, `mucca`, `marmotta`, `cervo`, `volpe`, `sanbernardo`, `aquila`, `piccione`, `cane`, `gatto`, `corvo`, `pecora`, `maiale`, `gallina`, `oca`, `cicogna`, `rondine`.
- **Cielo**: `mongolfiera`, `dirigibile`, `aereo`, `elicottero`, `parapendio`, `aquilone`.

Dove stanno lo decide il gioco: mai a meno di tre metri dall'asfalto. Non si può mettere nessuno in mezzo alla strada, e nessuno si può investire: si scansano tutti. Se il file ha un errore, la mod dice riga e motivo.

### Le parole: `testi/NOME.txt`

Una riga per frase, `ORIGINALE = TRADUZIONE`. I pezzi che cambiano si scrivono `{1}`, `{2}`, nell'ordine in cui compaiono nell'originale, e nella traduzione si possono spostare:

```
Garage e piste = Garage and tracks
{1} CV a {2} = {1} hp at {2}
sorpassi {1} a {2} = overtakes {1} to {2}
```

Una mod che contiene solo `testi/` e `guida/` compare da sola fra le lingue, in *Impostazioni*, *Gioco*, *Lingua*.

Le scritte tutte in maiuscolo si traducono da sole a partire da quelle minuscole. Per sapere che cosa manca ancora, si gioca con la propria traduzione accesa e poi si legge il file:

```bash
./gioca.sh --raccogli-testi mancano.txt
```

### Gli obiettivi: `obiettivi/NOME.txt`

Si aggiungono a quelli del gioco e spariscono quando la mod si spegne; quelli raggiunti restano scritti. L'esempio è `mod/zanzara`; quelli del gioco sono in `data/obiettivi`.

```
categoria zanzara | Zanzara | ottagono | punti | verde

serie ronzio
conta km_mod/auto:ZANZ
gradi 5 50 200 700
unita km
nomi Ronzio | Notte d'agosto | Zampirone | Settecento
dice Percorri {n} km con la Zanzara.
icone zanzara | luna 8 -8 *0.6 ; zanzara | zanzara:verde | zanzara:oro ; serto

impresa puntura
metallo argento
se auto = ZANZ e vinta = 1
nome Puntura
dice Batti un avversario al volante della Zanzara.
icona bersaglio ; zanzara 0 -2 *0.75
```

**Categoria**: chiave, titolo, forma, trama, smalto. Forme: `tondo ottagono scudo esagono quadrato dentato cartello targa coccarda goccia`. Trame: `raggi griglia righe rombi diagonali maglie punti onde stelle pioggia`. Smalti: `grigio rosso arancio blu verde legno cemento vetro rosa`. Con la sola chiave si usa una categoria del gioco.

**Serie**: un contatore della carriera e quattro traguardi, dal bronzo al platino. Se i gradi scendono si vince scendendo. In `dice`, `{n}` è il traguardo; `uno` è la frase per quando vale 1; `cifre` i decimali; `unita` è facoltativa.

**Impresa**: una o più condizioni, unite da ` e `, con `= != < > <= >=`. Le parole si possono alternare: `auto = COUN|FGTO`. Con `@` davanti si guarda la carriera e non la corsa: `@vinte/pilota:SV >= 1`. `metallo` è `bronzo`, `argento`, `oro` o `platino`.

Le misure di una corsa:

| | |
|---|---|
| esito | `arrivo tempo percorso lunghezza metri penalita rimesse primato limatura fantasma prima_volta centesimi` |
| velocità | `vmax vmedia cento duecento quattrocento g_curva g_frenata g_spinta gmax` |
| acrobazie | `salti volo volo_tot volo_metri atterraggio capriola giri_morte viti tubi gallerie slalom chiocciole paraboliche chicane tornanti testa testa_kmh due_ruote due_ruote_tot` |
| guida | `deriva deriva_tot deriva_angolo testacoda cambi marcia_max giri_max limitatore gas_pieno freno mano retro litri senza_aiuti manuale pad` |
| fondo, metri | `asfalto terra ghiaccio neve erba acqua gelo` |
| tempo | `bagnato` e `al_buio` (metri), `acquaplaning` (s, il più lungo), `acquaplaning_tot`, `pozze`, `sorpresa` |
| danni | `intatta carrozzeria meccanica rotti staccati forate a_terra vetri botte botta incidenti capovolte ammollo freni_max gomme_max acqua_max olio_max rotto:PEZZO perso:PEZZO` |
| spettacolo | `spettacolo serie figure diverse serie_perse puliti firme medaglia primato_spettacolo figura:CHIAVE`; `medaglia` va da 0 (nessuna) a 4 (platino) |
| duello | `duello vinta persa pari distacco contatti sorpassi superato davanti scia svantaggio_max vantaggio_max stessa_auto` |
| quando | `ora notte giorno mese settimana` (0 è domenica) |
| parole | `auto pilota auto_sua pista`; `cielo`: `sereno nuvoloso nebbia pioviggine pioggia temporale asciuga scroscio neve sabbia`; `luce`: `solita alba giorno tramonto notte` (`notte` fra i numeri è invece l'orologio vero di chi gioca) |

Tempi in secondi, distanze in metri, velocità in km/h, accelerazioni in g, carrozzeria e meccanica da 0 a 100. I pezzi si scrivono come nel rapporto dei danni, con `_` al posto degli spazi e senza punti: `rotto:sospensione_ant_sinistra`.

I contatori della carriera sono quelli di `registro/contatori.txt`; con `*` in fondo si conta quanti ce ne sono: `arrivi/pista:*` è il numero di piste finite. Le corse con un'auto o un pilota di una mod non entrano nella carriera del gioco, ma hanno i loro: `corse_mod arrivi_mod vinte_mod km_mod`, anche auto per auto, `km_mod/auto:ZANZ`. Gli obiettivi di una mod valgono con qualunque auto; al massimo 400 traguardi.

### Lo spettacolo: `spettacolo/listino.txt`

Un file solo, che prende il posto di quello del gioco per intero: conviene partire da una copia.

```
figura deriva | Di traverso | 50 | 6 | m | 2000
firma ZANZ | salto | 1.5 | Puntura dall'alto
respiro 5
scatto 0.5
massimo 5
```

| Riga | Che cosa dice |
|---|---|
| `figura CHIAVE \| nome \| base \| per unità \| unità \| tetto` | quanto vale una figura. Ci vogliono tutte e dieci: `salto capriola giro vite parete slalom deriva piroetta due_ruote sorpasso` |
| `firma AUTO \| figura \| volte \| nome` | la specialità di un'auto, da 1 a 5 volte il valore normale |
| `respiro` | secondi di calma prima che la serie si incassi, da 1 a 30 |
| `scatto` | quanto sale il moltiplicatore a ogni figura diversa, da 0 a 5 |
| `massimo` | fin dove arriva il moltiplicatore, da 1 a 20 |

Le figure le riconosce il gioco: una mod non ne può aggiungere. Anche le soglie delle medaglie escono da questi valori. Se cambia un valore, i primati di spettacolo hanno una classifica loro e i punti non entrano nella carriera; se cambiano solo i nomi, resta tutto insieme.

### Le lezioni: `scuola/NOME.txt`

Si aggiungono a quelle del gioco; una lezione con la stessa sigla di una del gioco la sostituisce, e ha voti a parte. Le lezioni di una mod non entrano nei gradi né nei contatori della carriera.

```
capitolo mio | Il mio capitolo | Una frase che lo racconta.

lezione curva_lunga
titolo La curva lunga
auto VETT
pista OVALE
cielo pioggia notte
senza sterzo
insegna Che cosa si impara, in tre o quattro righe.
consiglio Una frase corta.
serve rimesse = 0 | Mai rimesso in pista
misura deriva | Derapata più lunga | s | 1
medaglie 1 2 3 4
maestro 0.85
gesto 420 2 traverso=30 gas=0.6
```

| Riga | Che cosa dice |
|---|---|
| `capitolo CHIAVE \| titolo \| frase` | apre un capitolo; con la sola chiave si continua uno del gioco: `volante aria sottosopra traverso cielo auto esame` |
| `lezione SIGLA` | minuscole, cifre e trattini bassi. Le righe che seguono sono sue |
| `auto`, `pista` | la sigla dell'auto; il file della pista senza estensione, cercato in `scuola/piste/` e poi in `piste/`. La pista dev'essere un `.TRK` chiuso |
| `rivale SIGLA [AUTO]` | la lezione è un duello con quell'avversario |
| `cielo` | un tempo, un'ora, o tutti e due |
| `senza` | gli aiuti spenti: `cambio abs trazione sterzo` |
| `insegna`, `consiglio` | fino a 400 e 200 caratteri; al massimo quattro consigli |
| `serve CONDIZIONE \| come si dice` | come le condizioni degli obiettivi; al massimo cinque |
| `misura CAMPO \| come si dice \| unità \| cifre` | una misura di corsa della tabella qui sopra; `tempo` come unità scrive minuti e secondi |
| `medaglie` | bronzo, argento, oro, platino; se scendono, vince chi fa di meno |
| `maestro` | quanta aderenza usa chi la fa vedere, da 0,3 a 1 |
| `gesto METRI SECONDI …` | ciò che il maestro fa da quel metro: `mano`, `gas=`, `freno=`, `sterzo=` (-1 sinistra, 1 destra), oppure `traverso=GRADI`, `bilico=GRADI`, `piroetta=destra`. In ordine di strada, al massimo sessanta |

Per sapere se una lezione si può fare c'è il banco, che la fa correre al maestro e cerca i gesti: `banco scuola SIGLA` e `banco scuola SIGLA cerca 200 2 3 traverso`.

### I campionati: `campionati/NOME.txt`

Si aggiungono a quelli del gioco; con lo stesso nome di file ne prendono il posto. È la stessa grammatica dei campionati costruiti in gioco, che stanno in `campionati/miei` nella cartella del giocatore: il modo più comodo di farne uno è costruirlo lì e copiare il file. Quelli del gioco sono in `data/campionati`.

```
titolo Coppa dei Colli
motto Tre strade di montagna e un'auto sola.
icona valigetta ; coccarda 8 -8 *0.5
livello 3
auto COUN VETT
rivali BR=COUN SV=VETT
assetto libero
ripartenze 5
punti 10 7 5 4 3 2 1
pulita 1
tappa CTRACK04 pioggia notte
tappa DEFAULT sorpresa auto=LM02
```

| Voce | |
|---|---|
| `titolo`, `motto` | fino a 40 e 200 caratteri; il titolo è obbligatorio |
| `icona` | una scena, come quelle degli obiettivi |
| `livello` | la difficoltà dichiarata, da 1 a 6 |
| `auto` | le sigle ammesse, oppure `tutte` |
| `rivali` | `uguali` (la stessa auto di chi gioca) oppure `PILOTA=AUTO` per ciascuno |
| `assetto` | `libero` o `serie` |
| `ripartenze` | un numero per tutta la stagione, oppure `libere` |
| `punti` | dal primo in giù; chi arriva dopo non può prenderne di più |
| `pulita` | punti in più per chi finisce senza rimesse |
| `tappa` | la pista, poi se si vuole il tempo, l'ora, `sorpresa` e `auto=SIGLA`. Da 1 a 60 |

Tempo: `nuvoloso nebbia pioviggine pioggia temporale asciuga scroscio neve sabbia`. Ora: `alba giorno tramonto notte`. Senza, sereno alla luce di sempre. Una pista che non è né del gioco né della mod dà un avviso: chi non ce l'ha non può correre quella tappa.

### Le icone: `icone/NOME.txt`

Un'icona è una **scena**, oggetti separati da `;` dal fondo al primo piano: `oggetto:colore x y *grandezza @gradi ~`. Il centro è `0 0`, x va a destra e y in giù; un oggetto grande sta fra -18 e 18; `~` lo specchia. Un `^` all'inizio tiene la scena dentro la cornice. Si possono usare tutti gli oggetti di `data/icone`, le auto (`auto:COUN_lato`, `_muso`, `_coda`) e i volti (`ritratto:SV_lieto`).

Un **oggetto** è un elenco di sagome, ognuna col suo materiale:

```
oggetto zanzara = arancio
  s 3 1.1 -4 3 -12 0 -15 13 : nero b0
  e -9 4 8 3.6 : $ b3
  punto 10 -1 2 2 : #f04030
```

| Sagoma | |
|---|---|
| `e x y rx ry` | ellisse |
| `r x y w h raggio` | rettangolo |
| `p n x y ...` | poligono, da 3 a 64 punti |
| `l x0 y0 x1 y1 w` | linea |
| `s n w x y ...` | spezzata |
| `a x y r da a w` | arco |
| `+ A B`, `* A B`, `! A` | unione, intersezione, contrario |

Al posto di una sagoma: `velo SAGOMA` tinge ciò che c'è sotto, `taglia SAGOMA` toglie, `punto x y w h` un quadratino di pixel, `scritta x y grandezza TESTO` lettere 3×5, `alone x y rx ry forza` una luce, `immagine x y grandezza FILE` un BMP a 256 colori col primo trasparente, `stacca` comincia un pezzo che fa contorno a parte.

Materiali: `oro argento acciaio ferro rame platino legno legno_scuro carta bianco nero inchiostro rosso rosso_scuro arancio giallo verde verde_scuro lime oliva petrolio ciano blu navy viola magenta rosa corallo pelle pelle2 marrone cuoio grigio ardesia ghiaccio vetro osso sabbia terra formaggio schermo buio asfalto cemento`, un `#rrggbb`, oppure `$`, il colore che dice la scena; quello dopo l'uguale vale se la scena non ne dice uno. In coda: `bN` quanto è spesso il rilievo, `tN` più chiaro o più scuro, `kN` la forza di un velo o di una luce, `netto` senza contorno, `piatto` senza luce.

### I caratteri: `caratteri/NOME.fnt`

Sono file binari. I nomi ammessi sono quelli di `data/caratteri`, e servono almeno le cifre e le lettere da A a Z. I numeri di più byte cominciano dal meno significativo.

| Byte | |
|---|---|
| 0–3 | `FNT2` |
| 4, 5, 6, 7, 8 | altezza, interlinea, larghezza dello spazio, distanza fra le lettere, larghezza fissa (0 se ognuna ha la sua) |
| 9–10 | quante lettere |
| poi, per ogni lettera | codice Unicode (4 byte), larghezza, altezza, riga da cui comincia (con segno), poi le righe: un bit per pixel, dal più alto, ogni riga arrotondata al byte |

### Controllo

Un file sbagliato, un oggetto che non c'è, una forma o uno smalto sconosciuti si dicono nella schermata delle mod e con `--controlla-mod`.

## Da riga di comando

| | |
|---|---|
| `--mod [FILE.stuntsmod]` | apre la schermata Mod, o propone di installare il file |
| `--controlla-mod COSA` | controlla una cartella o un pacco, senza aprire finestre; misura le auto |
| `--impacchetta CARTELLA [FILE.stuntsmod]` | controlla e scrive il pacco |
| `--raccogli-testi FILE` | le frasi mostrate che nessuna traduzione copre |
| `--senza-mod` | parte con tutte le mod ferme |

Un `.stuntsmod` è uno ZIP normale con dentro la cartella: si apre e si fa anche con un altro programma. `engine/build/banco` e `engine/build/foto` vedono una mod con `STUNTS_STRATI=/percorso/della/mod`.

## Diritti

Dare via una mod vuol dire dare via tutto quello che contiene. Le piste e i file del gioco del 1990 appartengono ai loro proprietari: non vanno messi in una mod. La licenza scritta in `mod.toml` si vede prima di installare.
