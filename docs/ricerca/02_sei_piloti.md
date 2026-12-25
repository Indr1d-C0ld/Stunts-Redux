# I sei piloti: che cosa c'era nel 1990 e che cosa c'è adesso

Studio per `data/piloti/*.toml` e per `engine/nucleo/src/{stile,pilota,duello}.cpp`. Chiuso il 23 dicembre 2026.

**Che cosa è originale e che cosa è nostro.** Dell'originale restano i nomi, l'ordine di forza e la tabella delle velocità. Soprannomi, età, profili, battute, colori, ritratti e tutta la guida sono scritti e disegnati per questo motore: dai file del gioco non è stata copiata nessuna immagine e nessuna frase.

## La tabella delle velocità

Ogni avversario del gioco DOS ha una risorsa `sped` nel proprio file `OPP1.PRE`…`OPP6.PRE`: sedici valori in miglia orarie. Il gioco la copia in memoria a `DS:95E0` e, a ogni passo, legge il valore che corrisponde all'elemento di pista (`1471:4701`). Lo studio precedente (`analisi/PILOTI.md`) aveva i sedici numeri ma non diceva a che cosa servisse ciascuno.

L'abbinamento viene dalle tabelle dei pezzi dell'eseguibile `MCGA.EXE`:

- `TRACKOBJECT`, a `DS:2098`, voci da 14 byte: il byte 9 è il fondo (0 asfalto, 1 terra, 2 ghiaccio);
- `TRKOBJINFO`, il byte `0x0D` è il codice di velocità dell'elemento;
- l'indice nella tabella `sped` è la somma dei due.

| Indice | Elemento | Bernie | Otto | Joe | Cherry | Helen | Skid |
|---:|---|---:|---:|---:|---:|---:|---:|
| 0 | rettilineo, asfalto | 120 | 150 | 120 | 150 | 170 | 200 |
| 1 | rettilineo, terra | 75 | 120 | 120 | 120 | 140 | 150 |
| 2 | rettilineo, ghiaccio | 50 | 100 | 100 | 80 | 100 | 100 |
| 3 | curva stretta, asfalto | 40 | 40 | 40 | 20 | 40 | 50 |
| 4 | curva stretta, terra | 30 | 30 | 30 | 10 | 30 | 30 |
| 5 | curva stretta, ghiaccio | 20 | 20 | 20 | 5 | 20 | 20 |
| 6 | curva larga, asfalto (anche sul viadotto) | 60 | 80 | 80 | 50 | 70 | 100 |
| 7 | curva larga, terra | 40 | 60 | 60 | 40 | 60 | 80 |
| 8 | curva larga, ghiaccio | 20 | 40 | 40 | 30 | 40 | 40 |
| 9 | curva sopraelevata | 90 | 120 | 110 | 120 | 140 | 175 |
| 10 | rampe, ponti e salti | 115 | 115 | 115 | 115 | 115 | 115 |
| 11 | slalom | 20 | 30 | 20 | 20 | 20 | 60 |
| 12 | chiocciola | 30 | 30 | 30 | 30 | 30 | 50 |
| 13 | chicane e cambi di carreggiata | 70 | 100 | 100 | 70 | 120 | 150 |
| 14 | giro della morte | 80 | 120 | 120 | 120 | 120 | 140 |
| 15 | tubo e avvitamento | 50 | 50 | 50 | 50 | 50 | 50 |

Il primo valore riduce anche la spinta del motore: `spinta × (1 − (200 − v₀) / 400)`. Bernie, che ha 120, usa l'80% del motore; Skid tutto. Sotto il bersaglio meno uno l'avversario accelera, sopra il bersaglio più tre frena: di pilotaggio nell'originale non c'è altro, perché la traiettoria è scritta nel percorso.

## Come diventa guida vera

Nel motore nuovo un avversario ha solo volante, gas, freno e cambio, come chi gioca. La tabella non può più dare la velocità in curva: quella la decidono gomme e strada. Diventa quindi **quanto ognuno osa rispetto al limite**.

- **Impegno in curva.** Il rapporto fra la voce del pilota e la migliore dei sei, elevato a 0,75. Cherry in una curva stretta ha 20 contro 50: impegno 0,50.
- **Tetto sul dritto.** La voce del rettilineo per 0,72, corretta con la radice della velocità massima dell'auto. Il fattore 0,72 tiene conto di strade più corte e tortuose.
- **Piede.** La formula della spinta dell'originale, uguale.
- **Rampe, giro della morte, tubo e avvitamento** non si rallentano mai: chi ha paura e arriva piano cade, qualunque sia la tabella.

Cinque numeri nuovi completano il carattere:

| | margine | costanza | reazione | corpo a corpo | difesa |
|---|---:|---:|---:|---:|---:|
| Bernie Rubber | 0,80 | 0,35 | 0,55 s | 0,00 | 0,00 |
| Otto Partz | 0,86 | 0,90 | 0,26 s | 0,15 | 0,25 |
| Joe Stallin | 0,90 | 0,88 | 0,24 s | 0,35 | 0,85 |
| Cherry Chassis | 0,86 | 0,72 | 0,20 s | 0,20 | 0,10 |
| Helen Wheels | 0,90 | 0,82 | 0,18 s | 1,00 | 0,45 |
| Skid Vicious | 0,92 | 0,96 | 0,14 s | 0,55 | 0,60 |

*Margine* è la quota di aderenza chiesta alle gomme. *Costanza* regola gli errori di stima, diversi a ogni gara perché dipendono da un seme. *Reazione* va dal verde al gas. *Corpo a corpo* e *difesa* contano solo quando le due auto sono vicine.

## Confronto con l'originale

Pista DEFAULT, due Countach. A sinistra i tempi misurati nel gioco DOS (`analisi/PILOTI.md`), a destra i nostri, senza traffico: `engine/build/banco rivali COUN DEFAULT 1`.

| | 1990 | rispetto a Skid | adesso | rispetto a Skid |
|---|---:|---:|---:|---:|
| Skid Vicious | 135,05 s | 1 | 146,6 s | 1 |
| Otto Partz | 148,90 s | 1,10 | 157,5 s | 1,07 |
| Helen Wheels | 152,50 s | 1,13 | 156,6 s | 1,07 |
| Joe Stallin | 153,15 s | 1,13 | 158,4 s | 1,08 |
| Cherry Chassis | 171,70 s | 1,27 | 171,8 s | 1,17 |
| Bernie Rubber | 173,55 s | 1,29 | 173,2 s | 1,18 |

L'ordine è quello, tranne Otto ed Helen, separati da un secondo e scambiati. I distacchi degli ultimi due sono più stretti che nel 1990 (17–18% invece di 27–29%). Non sono stati allargati a mano: per farlo Bernie e Cherry avrebbero dovuto frenare senza motivo.

## Il duello

- **Stessa fisica, stesse regole, stesse penalità.** L'avversario non accelera quando resta indietro e non rallenta quando scappa. Se esce di strada paga 5 secondi come chi gioca.
- **Contatti.** Le due scocche si urtano come corpi rigidi: la spinta tolta a una va all'altra, in proporzione alle masse.
- **Tratti dove si passa uno per volta** (giro della morte, tubo, avvitamento, slalom): chi segue si accoda. Dove ci vuole slancio, nell'avvitamento e nel giro della morte, si lascia più spazio prima di entrare, anche se si era affacciato di lato per sorpassare, e dentro alza il piede solo per non tamponare: frenare in salita a testa in giù vuol dire cadere. Un'auto ferma lì, per un incidente o apposta, dopo un attimo non fa più da tappo: si può attraversare. Altrimenti basterebbe parcheggiare all'imbocco per costringere l'altro a prendersi una penalità dopo l'altra.
- **Scia.** Appena dietro il paraurti di chi precede l'aria si muove già al 24% della sua velocità; l'effetto si dimezza ogni undici metri circa e sparisce di fianco. Si guadagna sul dritto, si perde carico in curva e in frenata. Il 24% è una nostra stima.
- **Tempo.** Vince il tempo finale, penalità comprese, non chi taglia per primo il traguardo.

## I ritratti

Sei facce inventate, scolpite e dipinte dal programma `engine/strumenti/volti.cpp`: solidi a distanza (SDF), luce da studio, riduzione a 256 colori. Non derivano dai ritratti digitalizzati del 1990 né da persone reali. Ognuno ha un'immagine grande per la scelta (224×280) e tre piccole per la radio e per l'arrivo: neutra, lieta, cupa.

```bash
ninja -C engine/build volti && engine/build/volti data/piloti/ritratti BR,OP,JS,CC,HW,SV 3
```

Le piccole usano solo i colori che non cambiano con lo scenario; la grande ne porta 96 propri, che la schermata di scelta carica al posto di quelli del mondo.
