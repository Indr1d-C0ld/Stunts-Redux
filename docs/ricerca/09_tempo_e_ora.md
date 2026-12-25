# Il tempo e l'ora

Fatto il 24/12/2026. Il codice: `engine/nucleo/meteo`, `engine/grafica/src/regia_cielo.cpp`, `engine/app/gioco_cielo.cpp`, e la parte `cielo` di `engine/piattaforma/src/sintesi.cpp`.

## La regola

**L'ora cambia la luce e basta. Il tempo cambia la strada.** Di notte, all'alba, col cielo coperto o nella nebbia la corsa è la stessa di sempre, bit per bit: stessi primati, stesso fantasma, stessi replay. Con pioggia, neve o sabbia la strada tiene meno, e i primati stanno a parte (`DEFAULT%pioggia`).

Niente è a caso. Il tempo è una funzione del cronometro, l'acqua una funzione del posto. La pozza che si vede è quella che si sente sotto la ruota, sta sempre lì, e l'avversario la trova dov'è per tutti. Per questo i replay di una corsa bagnata tornano identici.

## Che tempo può fare

| | Strada | Che cosa cambia |
|---|---|---|
| sereno, nuvoloso, nebbia | asciutta | solo ciò che si vede |
| pioggerella | velo da 0,2 mm | l'asfalto luccica, le pozze sono basse |
| pioggia | 0,8 mm | pozze vere |
| temporale | 1,7 mm | raffiche di traverso, lampi, tuoni in ritardo quanto sono lontani |
| ha appena smesso | si asciuga | la presa torna durante la corsa; c'è l'arcobaleno |
| arriva un acquazzone | asciutta, poi zuppa | si parte bene e si finisce sull'acqua |
| neve | coperta dove non è ripido | non ai tropici |
| tempesta di sabbia | lingue di sabbia | vento forte, si vede poco |

Ogni paesaggio ha i suoi: quelli impossibili non compaiono nell'elenco. "A sorpresa" tira a sorte alla partenza.

## La fisica

- **Presa.** Con un velo d'acqua ogni gomma scende alla sua quota (`bagnato`: 0,75 una stradale, 0,40 una slick). Oltre conta quanta acqua il battistrada riesce a mandare via (`drena`, in mm).
- **Acquaplaning.** Se sotto la gomma resta acqua, sopra una certa velocità la ruota galleggia. La velocità cresce con la radice della pressione della gomma: è la formula di Horne (NASA TN D-2056), 6,36 km/h per ogni radice di kPa. Si sente ruota per ruota: con due ruote in una pozza l'auto tira da quella parte.
- **Freno dell'acqua** sulle ruote, **vento** di traverso sulla fiancata, **aria** più fredda e più densa, che raffredda meglio e spinge di più.
- **Gomme.** 962, XJR-9 e March corrono con le slick: se piove i meccanici montano le loro da pioggia. Quattro e Delta hanno le chiodate per la neve. Chi ha scelto le gomme nell'assetto se le tiene.

Avversari e pilota automatico rifanno i conti con la strada che trovano e, se il tempo cambia, li cambiano durante la corsa.

## Quanto costa, in secondi

Pilota automatico, pista `DEFAULT`:

| | asciutto | pioggia | temporale | neve |
|---|---|---|---|---|
| Countach | 151,9 | 174,4 | 177,1 | 190,6 |
| Delta integrale | 157,3 | | | 169,0 |
| Porsche 962 | 122,1 | 143,4 | | |

Tutte e 41 le piste, danni reali, pilota automatico; si ferma dopo 15 rimesse:

| | arrivi | senza rimesse |
|---|---|---|
| temporale, Delta | 41 | 41 |
| temporale, XJR-9 | 41 | 41 |
| temporale, Countach | 41 | 34 |
| temporale, March | 41 | 37 |
| temporale, LM002 | 39 | 15 |
| neve, Delta | 41 | 38 |
| neve, March | 41 | 39 |
| neve, Countach | 37 | 14 |
| neve, NSX | 37 | 15 |
| neve, LM002 | 31 | 8 |
| sabbia, Corvette | 41 | 39 |

Dove non si arriva è quasi sempre una sopraelevata o un giro della morte: con quella presa non si prende abbastanza velocità. Non è stato truccato niente: si cambia auto, gomme o pista. Con il sereno la LM002 le finisce tutte.

## Ciò che si vede

- Fari veri: due coni con la portata e l'apertura di ogni auto. Un faro rotto è buio da quella parte.
- Asfalto lucido, pozze che riflettono cielo e auto, spruzzi, schizzi delle gocce, gocce sul parabrezza e tergicristalli col ritmo della pioggia.
- Strumenti accesi, ognuno del suo colore.
- Le strisciate restano per terra (le ultime 7000), sull'erba e sulla neve restano i solchi. Sul bagnato la gomma non segna.

Sempre 256 colori: ogni combinazione di paesaggio, ora e tempo ha la sua tavolozza.

## Ciò che si sente

Gocce sul tetto dall'abitacolo, fruscio da fuori, acqua sotto le ruote, spazzole, raffiche, tuoni. Nelle gallerie la pioggia si ferma. È misurato, non ascoltato: volumi e timbri vanno giudicati a orecchio.

## Stimato, non misurato

`bagnato`, `drena` e i dati dei fari sono scelti per tipo di gomma e di auto, non presi da prove pubblicate su questi undici modelli. Lo stesso vale per la presa di neve battuta e sabbia.

## Provare

`./gioca.sh --pista DEFAULT --tempo temporale --ora notte`. Col banco: `STUNTS_CIELO=temporale engine/build/banco tutte COUN`.
