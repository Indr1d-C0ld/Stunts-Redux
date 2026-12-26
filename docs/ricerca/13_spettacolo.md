# Lo spettacolo

Fatto il 26/12/2026. Il codice: `engine/nucleo/src/spettacolo.cpp` (la giuria), `engine/grafica/src/regia_spettacolo.cpp` (lo schermo). I dati: `data/spettacolo/listino.txt`, `data/obiettivi/8f_spettacolo.txt`.

Nell'originale del 1990 non c'è: è una nostra aggiunta, e i suoi valori sono scelte di gioco, non misure prese da qualche fonte.

## Le regole

1. **La corsa non se ne accorge.** La giuria legge lo stato della gara dopo ogni passo e non lo scrive: stessa impronta bit per bit con e senza.
2. **La strada paga una volta sola.** Una figura vale solo se si è andati più avanti di dove si era già stati pagati. Così rifare un salto dopo una rimessa, o girare in tondo, non rende.
3. **Varietà prima che quantità.** Il moltiplicatore sale solo con figure diverse nella stessa serie.
4. **Rischiare costa.** Incidente o rimessa: serie persa. Botta oltre 3 m/s: serie incassata senza moltiplicatore. Al traguardo si incassa ciò che è aperto.
5. **Le medaglie escono dalla pista.** Si sommano le figure che la pista offre e i traversi che ci stanno in base alla lunghezza. Nessuna tabella a mano, quindi valgono anche per le piste di chi gioca.
6. **I punti si confrontano solo a parità di listino.** Con un listino cambiato, primati a parte e niente carriera. Al rallentatore i primati vanno nella classifica del rallentatore, come i tempi.
7. **Dopo aver ripreso a guidare da un replay** la giuria non c'è più: quella corsa non vale.

## Che cosa ha detto il banco

`engine/build/banco spettacolo` fa correre le undici auto sulle sedici piste col pilota automatico; `banco spettacolo tutte matto` gli aggiunge colpi di freno a mano a caso.

- **Pulito**, 176 corse: bronzo quasi ovunque ci siano acrobazie (due volte argento). Sull'Anello veloce solo un'auto su undici ci arriva; sulle quattro piste senza acrobazie (Primo giro, Strada bianca, Passo del Lupo, Ponti di neve) niente punti a nessuno.
- **Spericolato**, 176 corse: nessuna medaglia 10, bronzo 50, argento 70, oro 40, platino 6.

Figure riconosciute nelle corse spericolate: 2146 di traverso, 256 salti, 119 giri della morte, 88 slalom, 44 sulla parete, 43 avvitamenti, 12 piroette, 9 su due ruote, 1 capriola. I sorpassi qui non ci sono perché si corre da soli.

## Che cosa resta da confermare in mano

- Le soglie sono provate col pilota automatico, non con persone: oro e platino potrebbero risultare facili a chi derapa bene.
- Le soglie degli obiettivi di carriera sono scelte a occhio.
