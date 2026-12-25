# Gli interni delle undici auto

25/12/2026. Come sono fatti gli abitacoli, che cosa viene da fonti e che cosa è ricostruito.

## Che cosa dicono le fonti

| Auto | Trovato | Fonte |
|---|---|---|
| COUN | strumentazione completa in una scatola rettangolare, clima elettronico, vetri elettrici, sedili rivisti | [S1] |
| FGTO | plancia scamosciata contro i riflessi, strumenti Veglia arancio, ausiliari al centro girati verso chi guida | [S2] |
| VETT | plancia nuova dal 1990: velocità in cifre, contagiri e strumenti minori a lancetta, airbag per chi guida | [S3], [S4] |
| AUDI | plancia in un pezzo rivestita di pelle, tre strumenti in consolle, comandi dei differenziali | [S5], [S6] |
| LANC | molti strumenti gialli su nero, Alcantara | [S7] |
| LM02 | pelle e radica, plancia verticale, strumenti da Countach | [S8] |
| P962 | contagiri al centro, pressione del turbo regolabile dal sedile | [S9] |
| JAGU | solo l'essenziale, volante semplice | [S10] |

PC04 e ANSX seguono ciò che di quelle auto è noto a tutti: cinque quadranti in fila e chiave a sinistra per la 911; plancia bassa, consolle inclinata e volante a tre razze con airbag per la NSX. Nessuna fonte è stata letta apposta.

## Che cosa è ricostruito o stimato

- **JAGU, P962, PMIN**: descrizioni precise dell'abitacolo quasi non se ne trovano. Disposizione dei pannelli, etichette e numero di interruttori sono una ricostruzione plausibile.
- **Colori**: pelle champagne della Countach, rossa della GTO, blu della 911 e noce della LM002 sono scelte nostre, per distinguerle. Si cambiano dalla personalizzazione.
- **Posizioni al pixel**: nessuna è misurata da una foto. Le spie sono messe dove le mani non le coprono, non dove stanno nell'auto vera.
- **Autoradio, clima, orologi**: tipi generici, senza marche.

## Le linee

Ogni plancia ha una `curve` da 0 a 1, che raccorda ogni angolo in proporzione ai lati. Vale anche per cuciture, bocchette, autoradio, finestrini, inserti delle portiere e sedili. È una stima a occhio del carattere di ciascuna.

| Avvolgenti | Raccordate | Tese ma imbottite |
|---|---|---|
| ANSX 1, VETT 0,95, PC04 0,9, PMIN 0,9 | JAGU 0,85, FGTO 0,75, P962 0,7 | COUN, AUDI, LANC, LM02 0,35 |

## Le spie

| Spia | Si accende quando |
|---|---|
| olio | la pressione scende sotto 1 bar |
| acqua | si superano i 112 °C |
| batteria | la tensione scende sotto 12,4 V |
| freno | il freno a mano è tirato |
| abs, slitta | l'aiuto sta lavorando |
| riserva | resta meno del 12% di benzina |
| turbo | la pressione supera 0,25 |
| cambiata | si è al 94% del limitatore |
| fari | è buio |

## Costo

Tempo di CPU per disegnare la plancia, sulla stessa macchina occupata: 25-30 ms contro 22-29 di prima (15 e 18 per la March), sommando tutti i fili di esecuzione. In tempo reale la più cara ha preso 6,7 ms, la vista di lato più cara 8,5.

## Fonti

- **[S1]** <https://supercarnostalgia.com/blog/lamborghini-countach-25th-anniversary>
- **[S2]** <https://supercarnostalgia.com/blog/ferrari-288-gto>
- **[S3]** <https://www.corvsport.com/1990-c4-corvette/>
- **[S4]** <https://auto.howstuffworks.com/1990-corvette.htm>
- **[S5]** <https://carmagazine.co.uk/car-reviews/audi/sport-quattro>
- **[S6]** <https://supercarnostalgia.com/blog/audi-quattro-sport>
- **[S7]** <https://supercarnostalgia.com/blog/lancia-delta-hf-integrale-16v>
- **[S8]** <https://supercarnostalgia.com/blog/lamborghini-lm002>
- **[S9]** <https://www.hooniverse.com/porsche-962-driver-control-diagram-whos-in-control/>
- **[S10]** <https://www.supercars.net/blog/a-cut-above/5/>
