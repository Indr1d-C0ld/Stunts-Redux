# Danni: di che cosa è fatta ogni auto e come si rompe

Studio per le sezioni `[struttura] [pannelli] [meccanica] [ruote] [liquidi]` di `data/auto/*.toml` e per `engine/nucleo/src/danni.cpp`. Chiuso il 23 dicembre 2026.

![NSX colpita davanti e di fianco](../immagini/danni_nsx.png)

**Che cosa è documentato e che cosa è stimato.** Telaio, materiali della carrozzeria, posizione di radiatori e serbatoi e capacità vengono dalle fonti in fondo. Spessori, resistenze dei singoli pezzi e rigidezze per modello non sono pubblicati: sono stime dichiarate, scelte per restare nell'ordine di grandezza degli studi sugli urti e corrette provandole. Nessuna di queste auto ha dati di urto pubblici completi.

## Le parti

I tipi di pezzo sono 51: 24 fra pannelli, vetri, luci e ali, 11 organi meccanici, 16 delle ruote (sospensione, freno, cerchio e gomma per ognuna). Ogni auto ne ha da 41 (la March) a 50 (Sport quattro e Delta). Chi non ha un pezzo non ce l'ha: la March è senza vetri laterali, le aspirate senza turbo, le due Porsche ad aria senza acqua.

| Ogni pannello ha | Ogni organo ha |
|---|---|
| materiale e spessore | il suo posto nell'auto: distanza dalla mezzeria, altezza, distanza dal muso |
| energia che assorbe prima di essere distrutto | quanti centimetri di schiacciamento lo separano dalla distruzione, una volta toccato |
| quanta ne restituisce senza conseguenze | il colpo secco oltre cui cedono gli attacchi |
| quanto resiste allo strofinio | che cosa succede alla guida quando peggiora |

| Materiale | Energia per mm di spessore | Come si rompe |
|---|---:|---|
| acciaio | 42 kJ | si piega, resta attaccato |
| alluminio | 18 kJ | si piega prima, resta attaccato |
| kevlar | 9,5 kJ | rimbalza, poi si sfibra e vola via |
| carbonio | 7 kJ | tiene, poi si spezza di colpo |
| vetroresina | 4,4 kJ | rimbalza, si crepa, vola via a pezzi |
| plastica | 3 kJ | si stacca |
| vetro stratificato, temprato | 0,60 e 0,24 kJ | il primo si incrina a ragnatela, il secondo esplode in granelli |

## Un urto

1. **Quanta energia.** È quella che la fisica del contatto dissipa davvero. Fra due auto si divide secondo la rigidezza: la più tenera si schiaccia di più.
2. **Quanto si schiaccia.** Legge di Campbell, usata nelle ricostruzioni degli incidenti [D12]: la forza per metro di fronte è `F = A + B · C`, con `C` lo schiacciamento. L'energia assorbita per metro è l'area sotto la retta, e da quella si ricava `C`. Dodici zone, con cinque coppie di valori per auto: muso, fianchi, coda, tetto e fondo. Ogni zona ricorda ciò che ha già assorbito: due colpi leggeri nello stesso punto fanno come uno più forte.
3. **Chi viene raggiunto.** Se lo schiacciamento arriva dove sta un organo, quello si rompe in proporzione. Per questo conta il disegno dell'auto e non una percentuale uguale per tutte.
4. **Lo strappo.** In un colpo secco cedono anche attacchi e connettori lontani dalla lamiera piegata.
5. **Il segno.** Punto, direzione, profondità e strisciata restano scritti: la grafica li usa per piegare la carrozzeria proprio lì.

## L'uso

- **Botte alle ruote.** Conta la velocità di caduta che una ruota sola ferma in un colpo, non il carico: un giro della morte carica molto e non rompe niente. Guidando bene, su tutte le piste, non si passano 6,1 m/s (8 la LM002, che pesa il doppio); le sospensioni cominciano a cedere fra 6,5 e 10,5 secondo l'auto.
- **Calore.** Acqua e olio si scaldano con la potenza e si raffreddano con la velocità. Con il radiatore rotto l'acqua esce, la temperatura sale, sopra 118 °C il motore si consuma. Senza olio la pressione cade e il motore dura poco.
- **Freni, frizione, gomme, benzina** si consumano per come li si usa.
- Guidando bene non si rompe nulla: acqua sotto 94 °C, olio sotto 93, freni sotto 192, meno dello 0,5% di gomma al chilometro.

## Che cosa cambia nella guida

| Guasto | Effetto |
|---|---|
| motore, turbo, impianto elettrico | meno coppia, perde colpi, fuorigiri più basso; alla fine si ferma |
| raffreddamento, lubrificazione | nessun effetto subito, poi il motore cede: è il tempo per decidere |
| cambio | s'impunta, poi una marcia non entra più |
| frizione, trasmissione | slitta; con il semiasse rotto il motore gira a vuoto |
| sterzo | sterza meno e tira da una parte: per andare dritti si tiene il volante storto |
| sospensione | molla e ammortizzatore più deboli, auto più bassa in quell'angolo, ruota inclinata |
| cerchio, gomma | tiene meno, perde aria; a terra perde più di metà dell'aderenza e tira dalla sua parte. La LM002 ha gomme fatte per viaggiare anche così [D7] |
| carrozzeria, ali | più resistenza all'aria, meno carico davanti o dietro |

Il pilota automatico e i sei avversari hanno gli stessi guasti e vanno più piano quando l'auto è rotta.

## Il punto debole di ognuna

Misurato con `banco danni`: urto a 45 km/h contro un ostacolo che non cede. Di fianco cede sempre anche la sospensione di quella ruota.

| Auto | Telaio e pannelli | Davanti | Fianco, all'altezza della ruota posteriore | Dietro |
|---|---|---|---|---|
| Honda NSX | scocca e pannelli d'alluminio [D1] | radiatore | solo la ruota | scarico |
| Audi Sport quattro | scocca d'acciaio, pannelli in kevlar e vetroresina, porte d'acciaio [D2] | **motore**, radiatore, olio | solo la ruota | serbatoio |
| Countach 25° Anniversario | tubi d'acciaio, pannelli d'alluminio [D3] | elettricità, sterzo; mai i radiatori | **radiatore e serbatoio** | scarico, semiassi |
| 288 GTO | tubi d'acciaio, vetroresina e kevlar, porte d'acciaio [D4] | radiatore | serbatoio | scarico, **frizione** |
| Jaguar XJR-9 | cellula di carbonio e kevlar [D5] | radiatore | solo la ruota, 32 cm di rientro | organi salvi |
| Delta integrale | scocca d'acciaio [D6] | **radiatore, turbo, olio**, poi motore | solo la ruota | serbatoio |
| LM002 | tubi d'acciaio pesanti, alluminio e vetroresina [D7] | radiatore | solo la ruota | organi salvi |
| Porsche 962 | cellula d'alluminio, kevlar e vetroresina [D8] | muso e parabrezza, organi salvi | solo la ruota | ala, organi salvi |
| 911 Carrera 4 | scocca d'acciaio zincato [D9] | serbatoio | olio | **motore a sbalzo**, scarico |
| March-Porsche | cellula di carbonio e alluminio [D10] | ala e muso, organi salvi | solo la ruota | ala, organi salvi |
| Corvette ZR-1 | telaio d'acciaio, vetroresina [D11] | radiatore | solo la ruota | serbatoio, scarico |

La 911 ha il radiatore dell'olio nel parafango anteriore destro: quell'angolo è il suo punto delicato.

![Countach dopo tre urti: davanti, di fianco e sul tetto](../immagini/danni_countach.png)

## Realistico, non frustrante

- A passo d'uomo resta un graffio, mai un guasto.
- **R** porta in officina: 5 secondi di penalità come sempre, più il tempo dei meccanici, da zero a 8 secondi al massimo. Tornano a posto gli organi, non la carrozzeria. In corsa un riquadro dice quanto costerebbe fermarsi.
- Quattro livelli, dal garage o dalla pausa: spenti, solo a vista, ridotti, reali.
- Con «solo a vista» la guida resta identica, bit per bit, a quella senza danni.

`banco maldestri` misura quanto pesa a chi guida male: un pilota che spinge troppo e ogni quindici secondi circa sbaglia (sterza da una parte, stacca tardi, schiaccia il gas in curva), fino a dieci minuti per gara, undici auto su tre piste. Con i danni solo a vista si ferma 2,6 volte per gara, con quelli reali 3,8.

## Fonti

Le schede delle auto rimandano a queste sigle.

- **[D1]** Honda, sviluppo della NSX: <https://global.honda/en/heritage/episodes/1990thensx.html>
- **[D2]** Motor Sport, maggio 1984, Sport quattro: <https://www.motorsportmagazine.com/archive/article/may-1984/30/quattro-sport-for-short/>; Supercar Nostalgia: <https://supercarnostalgia.com/blog/audi-quattro-sport>
- **[D3]** Supercars.net: <https://www.supercars.net/blog/?p=217053>; Supercar Nostalgia: <https://supercarnostalgia.com/blog/lamborghini-countach-25th-anniversary>; LamboCars: <https://www.lambocars.com/countach-25th-anniversary-specs-performance/>
- **[D4]** Supercar Nostalgia: <https://supercarnostalgia.com/blog/ferrari-288-gto>; Evo: <https://www.evo.co.uk/ferrari/11375/birth-of-an-icon-ferrari-288-gto>
- **[D5]** Motor Sport, giugno 2006: <https://www.motorsportmagazine.com/archive/article/june-2006/44/jaguar-xjr-9>; Evo: <https://www.evo.co.uk/jaguar/202674/jaguar-xjr-9-the-anatomy-of-a-group-c-racer>
- **[D6]** Delta integrale: scocca portante d'acciaio, conoscenza generale senza una fonte letta apposta.
- **[D7]** Supercar Nostalgia: <https://supercarnostalgia.com/blog/lamborghini-lm002>; Lamborghini: <https://www.lamborghini.com/en-en/history/lm002>
- **[D8]** Porsche, 40 anni di Gruppo C: <https://media.porsche.com/mediakit/40-years-group-c/004-iframe/06/962-en.html>; Ultimatecarpage: <https://www.ultimatecarpage.com/spec/754/Porsche-962C.html>
- **[D9]** Design911, radiatore dell'olio della 964: <https://www.design911.co.uk/p/radiator-oil-cooler-for-porsche-964-1989-94-and-993-1994-97-96420722001-96420722002-96420722003-96420722004/>
- **[D10]** 8W, progetto della March 90P: <https://8w.forix.com/march90p-design.html>; Porsche: <https://newsroom.porsche.com/en/2026/history/porsche-single-seater-history-2708-indycar-43896.html>
- **[D11]** CorvSport, Corvette 1990: <https://www.corvsport.com/1990-c4-corvette/>
- **[D12]** J.S. Held, coefficienti di rigidezza frontale: <https://jsheld.com/uploads/Vehicle-Frontal-Crush-Stiffness-Coefficients-Trends.pdf>
