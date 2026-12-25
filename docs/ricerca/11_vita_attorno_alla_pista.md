# La vita attorno alla pista

Fatta il 25/12/2026. Il codice: `engine/grafica/{figure,mezzi,vita}`, `engine/app/gioco_taccuino.cpp`. I dati: `data/vita`, `data/obiettivi/8e_vita.txt`, `data/icone/vita`.

## Le regole

1. **La corsa non se ne accorge.** La vita legge la gara e non la scrive: stessa impronta bit per bit con tutti, pochi o nessuno.
2. **Nessuno si può investire.** Persone e animali si scansano sempre, anche a 240 km/h; gli oggetti leggeri invece volano. Non c'è nessun obiettivo che premi il puntare la gente: `scansati` si conta, ma non dà niente.
3. **Mai sulla strada.** Nessun posto a meno di 2,9 m dal bordo. Vale anche per le mod, perché i posti li sceglie il gioco. Fa eccezione il commissario che soccorre un'auto ferma.
4. **Ognuno a casa sua.** Una specie sta in due scenari al massimo e i vestiti non si ripetono. Fanno eccezione i velivoli.
5. **Sempre gli stessi.** I posti dipendono dalla pista: rifacendola si ritrova la stessa gente. L'orologio è quello della gara, quindi vale anche nei replay.

## Come sono disegnati

Persone, animali e oggetti sono scolpiti dal programma con volumi semplici e ritratti da otto lati, poi messi in scena come figure piatte rivolte alla telecamera. I mezzi sono modelli interi. Gli atti (guardare, applaudire, esultare, spaventarsi, brucare, correre, volare) sono fotogrammi veri, non una figura che scivola.

La prima pista di uno scenario costa da mezzo secondo a poco più di uno in più di caricamento, le successive poche decine di millisecondi. Misurato su una macchina molto carica.

## Che cosa si conta

| Contatore | Quando |
|---|---|
| `applausi` | si passa a più di 80 km/h entro 32 m da un gruppo |
| `ovazioni` | un salto di oltre mezzo secondo, atterrato bene, entro 95 m da un gruppo |
| `spaventi` | un incidente entro 130 m da un gruppo |
| `abbattuti`, `abbattuti/cosa:*` | oggetti buttati all'aria |
| `avvistati/specie:*` | un abitante rimasto nel quadro per circa un secondo, abbastanza grande da riconoscerlo |

Le soglie degli obiettivi sono scelte a occhio, non misurate su carriere vere.

## Che cosa è nostro

Quasi tutto: l'originale non aveva pubblico né animali. Statura, andatura e distanza di fuga delle specie sono stime plausibili, non misure prese da una fonte. Le marche sulle transenne sono inventate.
