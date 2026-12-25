# Telaio vivo: sospensioni, sterzo, parti che si muovono

Progetto della fisica avanzata del mezzo e dati delle undici auto. 24 dicembre 2026.

**Come leggere i numeri.** [T1], [T2]... rimandano alle fonti in fondo; [T5e] vuol dire letto solo nel riassunto di un motore di ricerca, quindi meno sicuro. [C] è calcolato, [S] è una stima ragionata.

## Che cosa mancava

Fino al 24 dicembre 2026 il mezzo era un corpo rigido su quattro molle. Le ruote non avevano un peso loro: seguivano il suolo all'istante, salivano dritte, restavano sempre perpendicolari all'auto. Il fondo era liscio come vetro. Quello che si vedeva muovere (rollio, beccheggio) era giusto, ma le parti non si muovevano una rispetto all'altra.

## Che cosa c'è adesso

| Parte | Come si muove | Che cosa cambia nella guida |
|---|---|---|
| **Ruota e mozzo** | hanno la loro massa, fra la molla della sospensione e quella della gomma: saltellano da soli, a 10-17 Hz | sul mosso la ruota perde contatto e aderenza; una ruota pesante peggio di una leggera |
| **Geometria** | salendo, la ruota si inclina e sterza un poco da sola, secondo lo schema della sospensione | tenuta in rollio, reazioni sulle buche, sottosterzo o nervosismo propri di quell'auto |
| **Centri di rollio, anti-affondamento** | una parte del carico passa dai bracci e non dalle molle | quanto l'auto si corica, quanto si siede e affonda |
| **Ammortizzatori** | compressione ed estensione diverse, più morbidi quando la botta è veloce | la strada sconnessa si copia, l'atterraggio si assorbe |
| **Sterzo** | la scatola segue il volante con un piccolo ritardo; la forza che riallinea le gomme torna alle mani | il volante si alleggerisce prima di perdere l'avantreno; gli scossoni si sentono e si vedono |
| **Boccole** | le ruote cedono di frazioni di grado sotto carico | carattere: rassicurante o nervoso |
| **Telaio** | l'avantreno e il retrotreno si torcono uno rispetto all'altro | le barre di un telaio molle lavorano a metà |
| **Motore sui supporti** | si inclina quando dà coppia, trema al minimo | si vede e si sente; la massa che gira spinge sull'auto quando cambia regime |
| **Masse che girano** | ruote e motore, accelerando o frenando in volo, fanno ruotare l'auto | gas in volo: il muso si alza; freno: si abbassa |
| **Gomme** | si scaldano strisciando, si raffreddano correndo | fredde o cotte tengono meno |
| **Fondo** | asfalto, terra, ghiaccio ed erba hanno ognuno la loro ruvidità, sempre la stessa nello stesso punto | sulla terra l'auto balla davvero |
| **Aria sotto l'auto** | nelle tre auto a effetto suolo il carico dipende da quanto il fondo è vicino a terra | in frenata il muso scende e carica di più, la coda si alleggerisce |
| **Pannelli allentati** | cofano, porte, ali con gli attacchi rovinati oscillano sulle cerniere | si vede; fino a quando volano via |

Tutto è deterministico e a passo fisso: 480 passi al secondo per il corpo, 1920 per le ruote. Un'auto intatta sullo stesso percorso con gli stessi comandi dà sempre lo stesso risultato, bit per bit.

## Il modello

### La ruota

Ogni ruota ha una coordinata, la corsa `s` lungo l'asse verticale dell'auto, e una velocità propria `w` in quella direzione, nel mondo:

```
m_r · dw/dt = N·cos(n, alto) + attriti lungo l'alto − F_sosp − m_r·g·alto + m_r · v·(ω × alto)
ds/dt = w − v_attacco · alto
```

`N` viene dallo schiacciamento della gomma (molla verticale più un po' di smorzamento), `F_sosp` da molla, ammortizzatore, barra, tampone e bracci. L'ultimo termine è quello che tiene la ruota a terra dentro un giro della morte. Lungo le altre due direzioni la ruota si muove con l'auto, e la sua massa conta con quella dell'auto.

Sul corpo la sospensione spinge solo lungo l'alto, e muove solo la massa sospesa; le forze della gomma nel piano della strada muovono la massa intera.

### I bracci

La forza laterale di una ruota, con il centro di rollio ad altezza `h` e carreggiata `t`, dà ai bracci una componente verticale `F_y · h / (t/2)`. La forza longitudinale fa lo stesso secondo la quota di anti-affondamento. Sono i due modi in cui un'auto vera resta più piatta di quanto direbbero le sue molle.

### L'inclinazione

```
campanatura = statica − recupero · (corsa − corsa da ferma) + incidenza · sterzata
```

Conta l'angolo con la strada, non con l'auto: una ruota che si raddrizza rispetto alla carrozzeria mentre la carrozzeria si corica resta dritta per terra. Una ruota inclinata spinge verso il lato da cui pende e, oltre qualche grado, tiene meno.

### Il fondo

Un rilievo fisso, generato una volta e uguale per tutti, somma di onde da 0,8 a 25 metri con la distribuzione delle strade vere (ISO 8608). Si ripete ogni 102,4 metri. Le ampiezze, scarto medio: asfalto 2,2 mm, cemento e strutture 3, ghiaccio sabbiato 3,5, neve 6, terra 8, erba 14. L'impronta della gomma lo smussa.

La strada è disegnata con facce piatte, ma la ruota sente la curva che quelle facce approssimano: senza questa correzione, con ruote che hanno un peso, ogni spigolo fra due facce sarebbe un gradino. Per lo stesso motivo l'avvitamento è diviso in strisce più strette.

### Fine corsa, cerchio e fondo

Il tampone diventa più duro man mano che si schiaccia e restituisce poco più di metà dell'energia. Se la gomma si chiude del tutto, tocca il cerchio: un colpo secco, che può rovinare gomma e cerchio e che in ritorno spinge pochissimo. I paraurti sono arrotondati in pianta e hanno almeno 11° di attacco e di uscita: con gli spigoli vivi le auto larghe strisciavano il muso nell'avvitamento e perdevano velocità.

Sull'imbocco delle rampe, a 130 km/h, le auto basse graffiano il fondo. La LM002 no.

### I pannelli

Quando un cofano, uno sportello o una porta scende sotto il 55% di salute senza staccarsi, resta appeso alle cerniere. Lo muovono le accelerazioni dell'auto, il suo peso e il vento; un gancio lo ferma a 14°, 36° o 60° secondo il pezzo.

### Il volante

Il disegno del volante, delle mani e la vibrazione del gamepad leggono la cremagliera vera e la forza che le gomme rimandano indietro. Niente è animato a parte: se la ruota davanti prende una buca, il volante si muove perché si è mossa la ruota.

## I dati

| | Schema | Campanatura | Convergenza per ruota | Incidenza | Giri volante | Barre |
|---|---|---|---|---|---|---|
| ANSX | quadrilateri, molla elicoidale [T24] | −0,33 / −1,5° [T29] | −0,2 aperta / +0,35° chiusa [C] da −3,5 e +6 mm [T29] | 8° [T29] | 3,2, rapporto 18,2-20,8, senza servo [T24] | 18,3 / 17,5 mm [T25e, T27] |
| AUDI | McPherson davanti e dietro [T7] | −0,83 / −0,5° della quattro lunga [T9] | 0 / −0,08° [T9] | 1,5° [T9] | 3,25 [T7] | sì / sì [T7] |
| COUN | quadrilateri; dietro due molle per lato [T31] | [S] | [S] | [S] | 3,15, senza servo [T31] | sì / sì [T31] |
| FGTO | quadrilateri, portamozzi d'alluminio [T35] | [S] | [S] | [S] | 2,9, senza servo [T36e] | sì / sì [T35] |
| JAGU | quadrilateri e puntoni, molle di titanio [T50] | [S] | [S] | [S] | senza servo, durissimo sul veloce [T51] | [S] |
| LANC | McPherson; dietro McPherson con bielle [T1] | [S] | [S] | [S] | servo, piuttosto diretto [T1] | sì / sì [T2e] |
| LM02 | bracci oscillanti, molle elicoidali [T11] | [S] | [S] | [S] | 3,75, circolazione di sfere, servo [T11] | non elencate [T11] |
| P962 | quadrilateri; dietro bilanciere sopra i tunnel [T52] | [S] | [S] | più del solito, per alleggerire la ruota interna [T52] | rapporto 11, senza servo [T52] | a lama, regolabili [T52] |
| PC04 | McPherson; dietro bracci obliqui [T43] | 0 / −0,67° [T46] | +0,2 / +0,17° [T46] | 4,4° [T46] | servo [T49e] | 20 / 18 mm [T44e, T45e] |
| PMIN | quadrilateri e puntoni [T54e] | [S] | [S] | [S] | [S] | [S] |
| VETT | bracci d'alluminio; dietro cinque bracci, balestre trasversali di vetroresina [T16] | +0,5 / 0° [T18e] | 0 / 0 [T18e] | 6° [T18e] | rapporto 13 [T22] | 26 / 24 mm su un'altra C4 [T17e] |

**Torsione del telaio.** L'unico valore trovato è quello della 962C del 1985-86: 20.000 Nm per grado [T53], e la fama della versione IMSA era di essere elastica [T52]. Gli altri sono stime ordinate fra loro da ciò che le fonti dicono a parole: la XJR-9 in carbonio molto più rigida della 962 [T51, T52]; la March, con la vasca in alluminio a nido d'ape, sotto le auto in carbonio [T55e]; la NSX più rigida delle concorrenti [T24]; la Countach e la GTO su traliccio di tubi; la Corvette C4, aperta in alto, la più cedevole fra le recenti.

**Comportamenti da rispettare**, e da dove vengono:

- **NSX**: la ruota davanti chiude di 0,2° a tutta compressione e apre di 0,2° in estensione [T24]; il retrotreno chiude un poco in frenata, in accelerazione e in compressione [T24]; molta convergenza dietro, che tiene la coda al suo posto [T29].
- **964**: il sottosterzo è la lamentela ricorrente [T45e].
- **Delta**: tesa, il beccheggio si spegne subito; coda nervosa frenando piano [T1].
- **962**: autobloccante rigido, stabile e trattiva, sottosterzo nelle curve lente e medie, sterzo pesante [T52]; asse di rollio alto da ferma e vicino a terra col carico [T52].
- **XJR-9**: circa il 40% del carico davanti; a forte velocità la coda si siede, il centro di pressione arretra e il sottosterzo cresce; scivolando i tunnel si spengono [T51].
- **Countach**: assetto rifatto per le ruote larghe, guidabile ma fisica [T34e].
- **Corvette ZR-1**: piatta in curva, disturbata dalle buche [T23e].

**Non trovati per nessuna auto**: masse non sospese, escursioni in millimetri, centri di rollio, percentuali anti-affondamento, rigidezze alla ruota. Sono tutte stime [S], scelte secondo lo schema della sospensione, la massa delle ruote e l'epoca.

## Che cosa è cambiato per chi guida

Con le ruote che pesano e le molle che ballano, il computer cadeva più spesso, soprattutto dopo i salti. La fisica è rimasta quella; sono cambiate la guida e la velocità consigliata, che vale anche per il navigatore di chi gioca.

- **L'atterraggio si prevede.** Da ogni punto dove le ruote si staccano, una parabola dice dove si tocca terra. In aria non si conta sui freni, nei sette decimi dopo si conta su un quinto, e la curva subito dopo si prende il 7% più piano.
- **La frenata finisce prima del labbro.** Se dopo il salto c'è subito una curva, la velocità giusta si raggiunge venti metri prima dello stacco. Su 54 giri con partenze leggermente diverse le cadute sono scese da 8 a 2.
- **All'uscita dell'avvitamento la LM002 non rischia.** È alta e ne esce ancora su due ruote: lì il coraggio del pilota non conta. Skid Vicious ci cadeva 24 volte su 41 piste, ora una.
- **In volo si usano i pedali** per portare il muso parallelo alla strada che arriva.
- **Il cambio automatico scala prima in salita**, ma mai mentre il muso ruota: sul labbro di una rampa toglierebbe spinta nell'istante peggiore. Vale per tutti, chi gioca compreso.

## Le misure

`engine/build/banco telaio`, 24 dicembre 2026. Gradi per g di rollio, affondamento in frenata e seduta in accelerazione; sottosterzo in gradi alla ruota per g; forza alle mani a mezzo g; frequenza propria della ruota davanti e dietro; variazione del carico a 90 km/h sui tre fondi; tempo per fermarsi dopo una caduta da un metro.

| | Rollio | Affonda | Siede | Sottosterzo | Alle mani | Ruote | Asfalto / terra / erba | Si ferma in |
|---|---|---|---|---|---|---|---|---|
| ANSX | 2,7 | 1,5 | 1,4 | 1,5 | 9,9 Nm | 13 / 13 Hz | 4 / 14 / 24% | 1,2 s |
| AUDI | 3,5 | 2,5 | 1,4 | 1,6 | 3,6 | 12 / 13 | 5 / 15 / 26 | 1,2 |
| COUN | 2,3 | 1,6 | 1,8 | 1,3 | 8,2 | 12 / 13 | 4 / 15 / 26 | 1,4 |
| FGTO | 2,5 | 1,7 | 1,9 | 1,5 | 9,1 | 13 / 13 | 5 / 16 / 29 | 1,2 |
| JAGU | 2,6 | 0,8 | 1,0 | 0,4 | 11,5 | 16 / 16 | 16 / 27 / 42 | 0,8 |
| LANC | 4,4 | 2,2 | 1,4 | 1,8 | 5,3 | 13 / 13 | 5 / 15 / 26 | 1,5 |
| LM02 | 4,8 | 2,0 | 2,5 | 3,8 | 9,1 | 10 / 10 | 4 / 13 / 22 | 1,3 |
| P962 | 2,0 | 0,7 | 0,9 | 0,5 | 17,1 | 15 / 15 | 12 / 25 / 40 | 1,0 |
| PC04 | 3,8 | 2,1 | 1,1 | 1,6 | 5,1 | 13 / 13 | 4 / 13 / 23 | 1,2 |
| PMIN | 1,3 | 0,5 | 0,6 | 0,4 | 13,0 | 17 / 16 | 18 / 29 / 44 | 0,8 |
| VETT | 2,5 | 1,5 | 1,8 | 1,1 | 11,5 | 14 / 13 | 4 / 15 / 26 | 1,2 |

Accelerazione, velocità massima, frenata e tenuta sono rimaste quelle di prima: scarti sotto 0,1 s e 0,05 g. Gli urti di prova danno risultati identici.

## Fonti

- [T1] Motor Sport, agosto 1988, prova della Delta HF Integrale 8v: https://www.motorsportmagazine.com/archive/article/august-1988/38/wolf-in-sheeps-clothing/
- [T2] cars-data, Integrale 16V: https://cars-data.com/en/lancia/delta/1983/integrale-16v--5256/specs
- [T7] auto motor und sport, Sport quattro, dati tecnici: https://www.auto-motor-und-sport.de/test/audi-sport-quattro-1983/technische-daten/
- [T9] Isham Research, assetto della ur-quattro: https://quattro.sealtd.net/ishamresearch/quattro/four-wheel-alignment.html
- [T11] Lambocars, LM002: https://www.lambocars.com/lm002-specs-performance/
- [T16] CorvSport, Corvette 1990: https://www.corvsport.com/1990-corvette-specifications/
- [T17] CorvetteForum, discussioni sui codici delle molle C4: https://www.corvetteforum.com/forums/c4-tech-performance/1729924-spring-rate-code-info.html
- [T18] DigitalCorvettes, assetto di fabbrica C4: https://www.digitalcorvettes.com/threads/alignment-specs.16787/
- [T22] Corvette Story, dati 1990: https://corvettestory.com/specs/1990-Corvette-specs-options.php
- [T23] Autotrader NZ, prova della ZR-1 1991: https://autotrader.co.nz/showroom/chevrolet/corvette-zr-1-the-performance-option
- [T24] Acura News, cartella stampa NSX 1991: https://acuranews.com/en-US/releases/1991-acura-nsx-introduction
- [T25] tabella di un forum NSX, pagina non identificata
- [T27] NSX Club Britain, storia: https://www.nsxclub.co.uk/Cms/Spaces/PUBLIC/History+of+the+Honda+NSX
- [T29] NSX Prime, assetto di fabbrica: https://nsxprime.com/threads/alignment-setup.122894/
- [T31] Lambocars, Countach 25th Anniversary: https://www.lambocars.com/countach-25th-anniversary-specs-performance/
- [T34] Autozeitung, Countach 25th Anniversary: https://www.autozeitung.de/lamborghini-countach-25th-anniversary-classic-cars-207517.html
- [T35] Supercar Nostalgia, 288 GTO: https://supercarnostalgia.com/blog/ferrari-288-gto
- [T36] Ultimatespecs, 288 GTO: https://www.ultimatespecs.com/car-specs/Ferrari/474/Ferrari-288-GTO.html
- [T43] Ultimatespecs, 964 Carrera 4: https://www.ultimatespecs.com/car-specs/Porsche/3565/Porsche-911-Coupe-(964-series)-Carrera-4.html
- [T44] Rennlist, M030: https://rennlist.com/forums/964-forum/410415-m030-option.html
- [T45] Rennlist, barre posteriori C4: https://rennlist.com/forums/964-forum/22432-c4-rear-sway-bars.html
- [T46] Porsche Club GB, assetto 964 C4: https://porscheclubgb.com/forum/threads/4-wheel-alignment-964-c4.124493
- [T49] Wikipedia, Porsche 964: https://en.wikipedia.org/wiki/Porsche_964
- [T50] Wikipedia, Jaguar XJR-9: https://en.wikipedia.org/wiki/Jaguar_XJR-9
- [T51] evo, anatomia della XJR-9: https://www.evo.co.uk/jaguar/202674/jaguar-xjr-9-the-anatomy-of-a-group-c-racer
- [T52] Motor Sport, febbraio 2018, sotto la pelle della 956: https://www.motorsportmagazine.com/archive/article/february-2018/80/may-downforce-be-you
- [T53] Stuttcars, dati tecnici Porsche: https://www.stuttcars.com/porsche-917-technical-details/
- [T54] Classic Driver, March Indy 1990: https://www.classicdriver.com/en/car/march/indy-car/1990/851335
- [T55] Wikipedia, March 90P: https://en.wikipedia.org/wiki/March_90P
