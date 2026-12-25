# Replay e fantasma: come si registra una gara

24 dicembre 2026. Registrazione, file `.replay`, telecamere e fantasma.

## L'idea

La fisica è deterministica: con la stessa auto, la stessa pista, lo stesso seme e gli stessi comandi la corsa torna identica, bit per bit, danni compresi. Quindi non serve filmare niente. Si conservano i comandi, passo per passo, e la corsa si rifà.

Accanto ai comandi si conserva la **traccia**: dov'era l'auto, venti volte al secondo. Serve a due cose che i comandi da soli non danno:

- il **fantasma**, che corre accanto senza dover simulare una seconda auto;
- rivedere una corsa vecchia quando la fisica del gioco, o quell'auto, nel frattempo è cambiata.

## Registrare

Si registra sempre, da soli e in due, senza chiederlo. Il nastro contiene:

| | |
|---|---|
| comandi | gas, freno, sterzo, marce, freno a mano, a ognuno dei 480 passi al secondo; si scrive solo quando cambiano |
| eventi | aiuti accesi o spenti, livello dei danni, rimesse in pista |
| seme | da cui vengono tutte le scelte dell'avversario |

I comandi si arrotondano a un trentaduemillesimo **prima** di usarli per guidare, così quello che si rivede è quello che è successo e non una sua copia arrotondata. Il nastro gira ancora sei secondi dopo l'arrivo di tutti.

Per tornare indietro non si riparte dal via: ogni 2,5 secondi si tiene una copia intera della gara, e da lì si rifanno i passi che mancano. Quando le copie diventano tante se ne butta una su due.

## Il file

`NOME.replay` è un normale archivio ZIP:

| File | Contiene |
|---|---|
| `gara.txt` | pista, auto, avversario, tempo, data, versione, impronte: testo, una voce per riga |
| `assetto.txt` | l'assetto, se l'auto non era di serie |
| `comandi.bin` | il nastro |
| `traccia.bin`, `avversario.bin` | dov'erano le auto |
| `pista.trk` | la pista, **solo se l'ha costruita chi gioca** o viene da una mod |

Le piste del 1990 non entrano mai nel file: chi lo riceve deve avere le sue. Una prova lo controlla.

Tre minuti pesano circa 170 kB da soli e 280 kB in due.

Dove stanno, nella cartella di chi gioca:

| | |
|---|---|
| `replay/` | le corse tenute, col nome che gli si dà |
| `replay/primati/` | la più veloce per ogni pista e ogni auto: si aggiorna da sola, ed è il fantasma |
| `replay/cestino/` | quelle tolte dall'elenco |

## Aprire il file di un altro

Il gioco rifà tutta la corsa e la confronta con la traccia. I casi sono tre:

1. **Identica**: si vede tutto, danni compresi, e si può riprendere a guidare da un punto qualunque.
2. **Quasi**: un altro processore può arrotondare diversamente l'ultima cifra. Se la corsa rifatta resta a meno di 5 cm dalla traccia e arriva nello stesso tempo, vale come identica.
3. **Diversa**: l'auto o la fisica sono cambiate. Si rivede la traccia, senza danni, e il gioco lo dice. Riprendere la guida no: quell'auto non c'è più.

Se manca la pista, l'auto o l'avversario (forse erano di una mod) il gioco dice quale. Un file rovinato si rifiuta: in prova ne sono stati aperti seimila guastati a caso, senza una caduta.

## Il fantasma

È la traccia di una corsa finita, disegnata in trasparenza a puntini. Non tocca nessuno e non fa scia: esiste solo per chi disegna, la gara non sa che c'è.

Il distacco si calcola **a parità di strada**: quanto tempo ci aveva messo il fantasma ad arrivare dove sei tu adesso, penalità comprese. Così è giusto anche quando uno dei due è stato rimesso in pista.

Si sceglie prima del via, correndo da soli: nessuno, la propria corsa migliore con quell'auto, la più veloce della pista con qualunque auto, o un replay scelto dall'elenco. Le tre classi dei primati restano separate anche qui: di serie, con assetto, con le mod.

## Il regista

Una delle otto viste sceglie le inquadrature da sola: tribuna quando c'è una postazione buona, poi inseguimento, ruota, elicottero, orbita, cofano. Dalla tribuna stacca quando l'auto si allontana, dalle altre dopo tre o cinque secondi; nelle acrobazie resta dietro all'auto, e mentre è in volo non stacca. Dentro l'auto va solo a striscia nascosta, perché altrimenti copre il volante.

## Riprendere da qui

Da un replay esatto si può prendere il volante in un punto qualunque. Quella corsa da lì in poi è tua, ma non vale per i primati e il file lo porta scritto. Si impara così un pezzo difficile senza rifare tutto il giro.

## Misure

24/12/2026, macchina carica di altri lavori.

| | |
|---|---|
| corse rifatte dal nastro, Countach da sola | 41 su 41 identiche |
| corse rifatte dal nastro, Delta contro Skid Vicious | 41 su 41 identiche |
| rifare tre minuti di gara | 0,9 s da soli, 1,9 s in due |
| salto più lento in un punto a caso | 0,7 s |
| elencare cento replay | 12 ms |
| fisica prima e dopo questo lavoro | prestazioni, telaio, danni e duelli: tabelle identiche carattere per carattere |
| fotogramma del replay, stessa vista | come in gara |

Comandi: `banco nastri COUN` rifà una corsa per ogni pista e la confronta; `banco nastri LANC SV` lo fa in due; `banco replay FILE` legge un file, lo rifà e dice se torna.

## Che cosa non sappiamo

- Il confronto fra processori diversi è scritto ma non provato: qui c'è una macchina sola.
- Il gioco del 1990 aveva i suoi replay, in un formato suo. Non li apriamo: contengono i comandi per la sua fisica, che con la nostra porterebbero altrove.
