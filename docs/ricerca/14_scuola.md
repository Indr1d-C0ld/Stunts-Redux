# La scuola

Fatta il 26/12/2026. Il codice: `engine/nucleo/src/scuola.cpp` (lezioni, giudizio, maestro), `engine/app/gioco_lezioni.cpp` (in gioco), `engine/app/gioco_schermo_scuola.cpp` e `engine/grafica/src/regia_scuola.cpp` (lo schermo). I dati: `data/scuola/`, `data/obiettivi/8g_scuola.txt`. Le piste le costruisce `engine/strumenti/circuiti.cpp`.

Nell'originale del 1990 non c'è: è una nostra aggiunta. Nasce da un problema vero: il gioco riconosce dieci figure e sa quale riesce meglio a ogni auto, ma non diceva a nessuno come si fanno.

## Le regole

1. **La fisica è una sola.** Il maestro manda comandi, come chi gioca. Se una lezione non gli riesce si cambia la lezione, non l'auto.
2. **Ciò che si chiede si può fare.** In ogni lezione il maestro deve prendere almeno l'argento, e ogni platino è stato raggiunto almeno una volta dal banco. La prima metà la controlla una prova automatica.
3. **Una lezione non è una gara.** Niente primati, classifiche, fantasmi, righe nel registro né chilometri di carriera: solo il voto, in `scuola.txt`.
4. **Il voto si prende a velocità piena**, partendo dal via. Al rallentatore, o ripartendo da un replay, ci si allena.
5. **Gli aiuti spenti sono della lezione**, non di chi gioca: finita la lezione tornano com'erano.
6. **Le mod hanno voti a parte.** Se cambiano la lezione, la sua auto, la pista, l'avversario o la giuria, il voto porta un'impronta diversa e non entra nei gradi.

## Il maestro

È il pilota automatico delle dimostrazioni, più dei gesti scritti nella lezione. Alcuni sono comandi secchi (gas, freno, volante, freno a mano per tot secondi). Tre guardano l'auto e rispondono:

- **traverso**: stacca la coda col freno a mano, poi tiene l'angolo chiesto con il controsterzo e il gas;
- **piroetta**: gira finché il muso non torna avanti;
- **bilico**: tiene l'auto su due ruote.

Dove e quanto l'ha cercato il banco, `banco scuola SIGLA cerca`: prima tentativi a caso, poi ritocchi ai migliori.

## Che cosa ha insegnato il banco a noi

- **La piroetta** non riusciva mai col volante tenuto da una parte. A un quarto di giro l'auto va già all'indietro, e a farla girare è il volante dalla parte opposta: come nel testacoda in retromarcia. Adesso lo dice la lezione.
- **La LM002 in piano non si alza su due ruote**: scivola prima. In 120 tentativi per pista è successo solo dove la strada si inclina, cioè paraboliche, tubo e avvitamento. La sua lezione è finita nel catino.
- **La Sport quattro sulla terra**, a tutto gas e senza controllo della trazione, va fuori nei primi trenta metri: le ruote pattinano e il muso va largo. Il maestro parte con mezzo gas, e lo consiglia.
- **Da fermo a cento** con la GTO a tavoletta non ci si arriva: l'auto si intraversa. Il piede vale mezzo secondo e più.

## Le soglie

Per le lezioni a tempo: bronzo circa 1,25 volte il tempo del maestro, argento 1,10, oro poco sopra di lui, platino il tempo di un pilota automatico tirato quasi al limite. Per le figure: dalla distribuzione dei tentativi del banco.

## Che cosa resta da confermare in mano

- Le soglie sono provate col pilota automatico, non con persone. Derapate e piroette potrebbero essere più facili, o più difficili, con una levetta o con i tasti.
- *Permesso* chiede distacchi grandi perché il maestro stacca Bernie di quasi trenta secondi: forse la lezione merita un avversario più duro.
