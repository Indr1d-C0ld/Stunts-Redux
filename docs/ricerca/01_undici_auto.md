# Le undici auto: dossier e fonti

Dati tecnici reali per i file `data/auto/*.toml`. Ricerca chiusa il 22 dicembre 2026.

**Come leggere i numeri.** [F1], [F2]... rimandano all'elenco delle fonti in fondo; [C] è un valore calcolato da dati di fonte; [S] è una stima ragionata, da correggere appena si trova di meglio. Nei TOML ogni numero porta la sua etichetta. Quando un commento ha sia una fonte sia [S], la fonte sostiene il fatto descritto e il valore numerico è una stima.

**Limiti della ricerca.** Le pagine segnate «estratto» nell'elenco non si sono potute aprire: il dato viene dal riassunto del motore di ricerca e vale meno di una pagina letta. Gli articoli originali di Car and Driver e Road & Track non erano leggibili: i loro numeri sono di seconda mano, da siti che li riportano. Nessun manuale d'officina è stato consultato.

## Tabella riassuntiva

| Codice | Auto | Massa (kg) | Potenza | Coppia | 0-100 (s) | 400 m (s) | Vmax (km/h) | 100-0 (m) | Laterale (g) |
|---|---|---:|---|---|---:|---:|---:|---:|---:|
| ANSX | Honda NSX 3.0 (Acura NSX) | 1414 | 274 CV a 7100 | 285 Nm a 5300 | 5,8 | 13,8 | 270 | 37,7 | 0,88 |
| AUDI | Audi Sport quattro | 1346 | 306 CV a 6700 | 350 Nm a 3700 | 4,9 | 13,6 | 250 | 40,4 | 0,85 |
| COUN | Lamborghini Countach 25° Anniversario | 1745 | 455 CV a 7000 | 500 Nm a 5200 | 4,9 | 13,1 | 295 | 40,6 | 0,86 |
| FGTO | Ferrari GTO (288 GTO) | 1337 | 400 CV a 7000 | 496 Nm a 3800 | 4,9 | 13,2 | 305 | 42,0 | 0,87 |
| JAGU | Jaguar XJR-9 IMSA | 1030 | 628 CV a 7200 | 685 Nm a 5500 | 3,1 | 10,3 | 316 | 26,0 | 1,50 |
| LANC | Lancia Delta HF integrale 16v | 1308 | 200 CV a 5500 | 298 Nm a 3000 | 6,6 | 14,8 | 220 | 41,0 | 0,84 |
| LM02 | Lamborghini LM002 | 2920 | 450 CV a 6800 | 500 Nm a 4500 | 8,3 | 16,0 | 201 | 52,0 | 0,68 |
| P962 | Porsche 962 IMSA GTP | 995 | 649 CV a 7600 | 710 Nm a 5000 | 3,1 | 10,3 | 338 | 26,5 | 1,45 |
| PC04 | Porsche 911 Carrera 4 (964) | 1502 | 250 CV a 6100 | 310 Nm a 4800 | 5,7 | 13,8 | 260 | 39,2 | 0,89 |
| PMIN | March 90P-Porsche IndyCar | 853 | 738 CV a 11200 | 465 Nm a 8500 | 3,1 | 9,9 | 302 | 24,0 | 1,65 |
| VETT | Chevrolet Corvette ZR-1 | 1619 | 380 CV a 6000 | 502 Nm a 4800 | 5,1 | 13,2 | 283 | 38,5 | 0,94 |

La massa comprende pilota da 75 kg e mezzo serbatoio. Le prestazioni sono quelle scritte in `[attese]`: per le tre auto da corsa non sono misure ma calcoli.

## Verifica fisica

Tre controlli su ogni scheda:

- **Curva di coppia.** Il massimo di coppia × giri dà la potenza dichiarata entro il 2%, con la coppia massima al regime giusto.
- **Velocità massima.** È l'equilibrio fra potenza alla ruota, aria (densità 1,20) e rotolamento (0,013·m·g), entro il 4% e senza superare il limitatore.
- **Raggio delle gomme.** Sotto carico è 0,97 di quello libero.

| Codice | Potenza (kW) | Vmax attesa | Vmax calcolata | Scarto | Marcia e giri | Vmax banco | 0-100 atteso | 0-100 calcolato | 0-100 banco |
|---|---:|---:|---:|---:|---|---:|---:|---:|---:|
| ANSX | 201,5 | 270 | 278 | +3,1% | 5ª, 7560 | 277 | 5,8 | 6,1 | 6,6 |
| AUDI | 225,2 | 250 | 254 | +1,5% | 5ª, 7280 | 253 | 4,9 | 5,1 | 5,9 |
| COUN | 335,0 | 295 | 297 | +0,7% | 5ª, 7550 | 295 | 4,9 | 5,6 | 5,9 |
| FGTO | 293,9 | 305 | 306 | +0,4% | 5ª, 7370 | 303 | 4,9 | 6,0 | 5,7 |
| JAGU | 462,2 | 316 | 316 | -0,1% | 5ª, 7300 | 312 | 3,1 | 3,1 | 3,0 |
| LANC | 146,9 | 220 | 219 | -0,4% | 5ª, 5830 | 219 | 6,6 | 6,6 | 7,6 |
| LM02 | 331,1 | 201 | 203 | +1,2% | 4ª, 5430 | 203 | 8,3 | 9,1 | 10,0 |
| P962 | 477,5 | 338 | 338 | +0,1% | 5ª, 7630 | 336 | 3,1 | 3,1 | 3,1 |
| PC04 | 184,0 | 260 | 263 | +1,3% | 5ª, 6820 | 263 | 5,7 | 6,2 | 6,8 |
| PMIN | 543,0 | 302 | 302 | 0,0% | 6ª, 11310 | 298 | 3,1 | 3,0 | 2,9 |
| VETT | 279,6 | 283 | 291 | +2,7% | 5ª, 6310 | 289 | 5,1 | 5,9 | 5,8 |

La colonna «banco» è il programma `engine/build/banco prestazioni` lanciato su questi file la sera del 22 dicembre: è un riscontro indipendente dal mio calcolo. Il motore era in lavorazione e i numeri cambiano da una compilazione all'altra.

**Limite del controllo.** Per Jaguar e March la velocità attesa è essa stessa un calcolo, e per la Porsche 962 il cx è stato scelto per ottenerla. Su queste tre auto il controllo dimostra solo che i dati sono coerenti fra loro.

**Accelerazioni.** Sulle otto auto non da corsa i due modelli sono quasi sempre più lenti delle prestazioni pubblicate: il mio fino a 1,1 s sullo 0-100, il banco fino a 1,7 s. Fa eccezione la Lancia nel mio calcolo. Le cause probabili sono tre:

- Le prove americane di solito non contano i primi centimetri, che valgono circa 0,2-0,3 s [S].
- Diverse cifre sono dichiarazioni delle case e non misure.
- La partenza del banco è meno aggressiva di quella di un collaudatore: rispetto al mio modello perde altri 0,6-0,9 s con le quattro integrali.

Non ho ritoccato i dati per far tornare i tempi. Conviene lavorare prima sulla partenza simulata: frizione, giri di stacco, pressione del turbo già presente.

## Note per chi scrive la fisica

- **Capacità termica dei freni.** Il modello COUN aveva 62 kJ/K. Quattro dischi in ghisa da circa 30 cm pesano 28-36 kg [S], cioè 13-17 kJ/K. Con lo stesso criterio la Lancia, che ha dischi piccoli, sta a 9 e l'LM002 a 25. Con 62 i freni non si scalderebbero quasi mai.
- **Coppia frenante.** Nelle stradali vale 1,15 volte il bloccaggio, nell'LM002 0,95. Nelle auto da corsa vale 1,6-1,8 volte il bloccaggio da fermo, perché ad alta velocità la deportanza lo sposta molto in su. Senza ABS, a bassa velocità bloccano con poco pedale: è realistico.
- **Deportanza.** Il cz è riferito alla stessa `area` del cx. A 320 km/h la Jaguar porta circa 1900 kg in più, la 962 circa 1300, il March circa 1800 [C].
- **Laterale.** Per le auto da corsa il valore atteso vale intorno ai 100 km/h, dove conta quasi solo la gomma.
- **Autobloccanti e integrali.** I valori di blocco sono equivalenti medi [S]: Torsen, giunto viscoso, lamelle elettroniche e blocchi manuali reagiscono in modi diversi e un solo numero li appiattisce.

## Le auto

### ANSX: Honda NSX 3.0 (Acura NSX), 1990

**Carattere.** È la più equilibrata e precisa del gruppo [F3]. Il V6 VTEC gira fino a 8300 e la potenza arriva tutta in alto: va tenuta sopra i 5500 giri. Ha portanza bassa, ABS a quattro canali e il 58% del peso dietro [F1]. Perdona, ma se si alza il piede a metà curva il retrotreno alleggerisce [S].

**Strumenti.** Zona rossa a 8000, taglio del carburante a 8300 [F1]. Fondo scala non trovati: proposta contagiri a 10.000 e tachimetro a 300 km/h [S].

**Discordanze.**
- Velocità massima: 270 km/h la casa e R&T [F3], 262 (163 mph) Car and Driver, 273 un'altra prova [F2]. Scelto 270.
- 0-60 mph: 5,2 s Car and Driver [F2], 5,7-5,8 le altre riviste [F3]. Scelto il gruppo più numeroso.
- Massa: 1350 kg [F3] o 1365 [F1]. Scelta la scheda della casa.

**Scheda del gioco.** «3000cc 270 HP 0-60 5.2 165 MPH»: corretta nella sostanza (2977 cm3).

### AUDI: Audi Sport quattro, 1984

**Carattere.** Passo accorciato di 32 cm e motore tutto davanti all'asse: 56% del peso davanti [F4]. Trazione enorme e sterzo preciso, comportamento neutro per la prova tedesca [F4]. Sotto i 3000 giri è pigra, poi il turbo arriva di colpo [S]. Il passo corto la rende nervosa nei cambi di direzione [S].

**Strumenti.** Tachimetro a 300 km/h, contagiri a 8000. Manometro del turbo, benzina e voltmetro nel quadro; pressione olio, temperatura olio e temperatura acqua sulla consolle [F8]. ABS disinseribile con un comando [F8].

**Discordanze.**
- Coppia: 330 Nm a 4500 [F5] contro 350 a 3700 [F6], [F7]. Scelta la seconda, presente in più schede.
- Gomme: 225/50 VR 15 [F5], [F9] o 235/45 [F6], [F7]. Scelta la prima, dalle prove d'epoca.
- Passo: 2224 mm [F6] contro 2204 [F5]. Scelto il secondo.
- 0-100: 4,9 s misurati, 5,1 dichiarati [F4], 5,6 in un'altra scheda [F6].

**Scheda del gioco.** «2133cc 220 HP 6.1 145»: **sbagliata la potenza**. La Sport quattro ha 306 CV [F5]; circa 200 CV sono della quattro normale. Anche 6,1 s e 145 mph sono da quattro normale: la vera sta sotto i 5 s e a 250 km/h.

### COUN: Lamborghini Countach 25° Anniversario, 1988-90

**Carattere.** Comandi pesanti e visibilità scarsa, ma guida precisa [F15]; è larga due metri. Gomme posteriori da 345: trazione ottima e perdita di aderenza brusca [S]. Spinge forte da 4000 giri e il cambio a griglia va guidato con calma. Senza ABS.

**Strumenti.** Tachimetro e contagiri grandi, manometro dell'olio in mezzo; a sinistra temperatura olio e amperometro, a destra temperatura acqua e benzina [F13]. Per una Countach è documentato un tachimetro a 320 km/h di marca Stewart Warner [F21]. Scala del contagiri non trovata: proposta 9000 [S].

**Discordanze.**
- Massa: 1490 kg [F11], che è il peso della QV, contro 1590 a secco [F14], [F13]. Scelto 1590: l'Anniversario pesa circa 100 kg di più.
- Quinta marcia: 0,815 [F11] contro 0,707 [F12]. Con 0,815 a 295 km/h il motore sarebbe a circa 8600 giri, impossibile.
- Velocità massima: 295 km/h dichiarati; sulla QV misurati 286 e 298 [F15]. La versione americana a iniezione è più lenta.

**Correzioni al file di partenza.** Le marce erano quelle della LP5000 S (2,256-1,769-1,310-0,990-0,775) [F20]. Corretti anche retromarcia, raggi (erano quelli liberi), massa, cx, sterzo e capacità termica.

**Scheda del gioco.** «5162cc 420 HP 4.7 183»: cilindrata sbagliata (5167) e potenza della versione USA a iniezione; l'europea ha 455 CV.

### FGTO: Ferrari GTO (288 GTO), 1984

**Carattere.** Leggera, 400 CV e nessun aiuto. Sottosterzo nel lento, poi il turbo; l'arrivo della coppia è progressivo per l'epoca [F26]. Sopra i 3500 giri in seconda e terza può far pattinare le ruote [S].

**Strumenti.** Tachimetro a 320 km/h, contagiri a 10.000, fra i due pressione del turbo e pressione dell'olio [F22].

**Discordanze.**
- Velocità massima: 305 km/h dichiarati [F23], 303 misurati da ams e 290 da R&T [F26], 282 da Car and Driver [F24]. Scelto 305, vicino alla misura tedesca.
- 400 metri: 12,7 s [F23] contro 14,1 [F28]. Scelto 13,2, coerente con lo 0-160 misurato in 10,2-11,0 s [F26].
- Massa: 1160 kg a secco, 1280 in ordine di marcia [F23], 1306 pesati [F24]. Scelta la pesata.
- Cx: 0,34 [F25], altrove 0,31. Scelto 0,34, che dà la velocità giusta.

**Scheda del gioco.** «2855cc 394 HP 4.7 190»: corretta (394 hp sono 400 CV; 190 mph è il dato della casa).

### JAGU: Jaguar XJR-9 IMSA, 1988

**Carattere.** V12 aspirato: risposta immediata e coppia piena ovunque, all'opposto della Porsche. Telaio molto rigido e assetto duro [F31]. Circa il 50% di deportanza in più delle 962 [F35]: vince in curva veloce [S] e perde in rettilineo [F29]. Cambio March a innesti frontali, punto debole. Sterzo senza servo, freni non in carbonio [F31].

**Strumenti.** Nessuna descrizione trovata. Proposta [S]: contagiri a 9000 al centro, attorno pressione e temperatura dell'olio, temperatura dell'acqua, pressione della benzina. Le auto da corsa non hanno il tachimetro: il gioco può metterne uno piccolo a 400 km/h.

**Discordanze.**
- Cilindrata: 5996 cm3 per l'IMSA, 6995 per il Mondiale [F33]. Documentata la prima. I 750 hp e gli 828 Nm che si leggono ovunque sono del 7 litri.
- Potenza: circa 620 bhp, valore che la stessa rivista dice contestato e forse basso [F29]. Scelto perché è coerente con i 640 della 962 dati nello stesso articolo.
- Massa: 881 kg della versione Le Mans [F32]; quella dell'IMSA non l'ho trovata.

**Stime pesanti.** Coppia (in scala dal 7 litri), rapporti, gomme, limitatore, area frontale. Gli unici dati aerodinamici solidi sono deportanza e resistenza a 200 mph [F30].

**Scheda del gioco.** «flat 6 turbo 3500cc 520 HP 2.9 215»: **sbagliata del tutto sul motore**. È un V12 aspirato di 6 litri con circa 620 hp. Il testo sembra ricalcato su quello della Porsche.

### LANC: Lancia Delta HF integrale 16v, 1989

**Carattere.** Corta, alta, 63% del peso davanti, ma la coppia va per il 53% dietro [F36]: entra pronta e chiude la curva con il gas. Più affilata e più facile da far scivolare dietro della 8 valvole [F40]. Turbo pieno già a 2500-3000 giri: è la sovralimentata più dolce del gruppo. Sulla terra è quasi la migliore.

**Strumenti.** Tachimetro e contagiri grandi, poi pressione turbo, amperometro, benzina, temperatura acqua; pressione e temperatura dell'olio in alto sulla consolle; schema dell'auto con le spie [F38]. Fondo scala non trovati: proposta 240 km/h e 8000 giri [S].

**Discordanze.**
- 0-100: 5,7 s dichiarati [F36]; Autocar misurò 6,3 s sullo 0-60 mph [F40]. Scelto 6,6 s, ricavato dalla misura: 5,7 non torna con massa e coppia dichiarate.
- Velocità massima: 220 km/h dichiarati, 208 misurati da Autocar [F40]. Scelto 220, che torna con la potenza.
- Coppia: 298 Nm [F38], 304 [F36], [F37], 310 [F39], tutte intorno ai 3000 giri. Scelto 298.
- Massa: da 1205 [F39] a 1292 kg [F38]. Scelto 1250 [F36].

**Scheda del gioco.** «1995cc 200 HP 6.1 137»: corretta.

### LM02: Lamborghini LM002, 1986

**Carattere.** Quasi tre tonnellate, V12 della Countach e gomme da 345: accelera come una sportiva, frena male e rolla molto. Riduttore con marce alte, ridotte e sola trazione posteriore; differenziali che bloccano al 25% davanti, 100% al centro, 75% dietro [F43], [F42]. Fuori strada è la regina; su asfalto va anticipato tutto.

**Strumenti.** Tachimetro e contagiri, poi benzina, voltmetro, pressione olio, temperatura acqua e orologio [F43]. Fondo scala non trovati: proposta 260 km/h e 8000 giri [S].

**Discordanze.**
- Velocità massima: 188-190 km/h misurati da Car and Driver [F45], 201 [F43], 210 dichiarati [F42]. Scelto 201.
- Massa: 2700 kg [F42] o 3085 col pieno [F45]. Scelta la prima.
- Serbatoio: 290 litri [F42] o 169 [F43]. Scelto 290.
- Freni posteriori: tamburi, con misure diverse secondo la scheda [F44], [F43].

**Rapporti incerti.** Di fonte ci sono solo quinta, retromarcia e finale; le prime quattro marce sono [S]. Il rapporto del riduttore in marcia alta non è stato trovato ed è posto a 1:1. Se fosse più corto (1,2-1,3) i tempi di Car and Driver tornerebbero meglio.

**Scheda del gioco.** «5167cc 444 HP 7.7 126»: corretta (7,7 s sono sullo 0-60 mph).

### P962: Porsche 962 IMSA GTP, 1988

**Carattere.** Motore ad aria con una sola turbina grande: sotto i 3000 giri non succede quasi nulla, poi arriva tutto insieme [F53]. Cambio sincronizzato lento e differenziale bloccato, che la rende goffa nelle curve strette [F53]. Meno carico della Jaguar ma meno resistenza: è la più veloce in rettilineo.

**Strumenti.** Cruscotto nero opaco pieno di strumenti: contagiri, temperatura acqua delle due bancate, pressione benzina e olio, temperatura olio, consumo [F55]. Descrive una 962C raffreddata ad acqua; sull'IMSA ad aria niente temperatura acqua, al suo posto quella delle teste [S]. Contagiri a 10.000 e manometro turbo [S].

**Discordanze.**
- Motore: 2,8 litri nel 1984, 3,2 poi vietato nel 1987 [F54], quindi il 3,0 (2994 cm3) [F49]. Per il 1988 una fonte parla di motori raffreddati ad acqua [F54], ma la cronaca di Daytona descrive ancora il 3 litri ad aria [F29]. Scelto quest'ultimo.
- Potenza: 695 bhp a 8200 senza strozzatura [F49], circa 640 con quella da 57 mm del 1988 [F29]. Scelta la seconda; il regime di 7600 è [S].
- Aerodinamica: nessun dato per l'IMSA del 1988. L'area viene da una 962 del 1993 [F51]; la deportanza dal confronto con la Jaguar [F35]. I valori della 956 [F52] sono dello stesso ordine.
- Velocità: 338 km/h deriva da un catino «da 210 mph» [F29], non da un rilevamento. Il cx è scelto per ottenerla, quindi su quest'auto il controllo della velocità massima è circolare.

**Scheda del gioco.** «flat 6 turbo 3500cc 500 HP 2.8 215»: motore giusto come tipo, cilindrata sbagliata (3,0 o 3,2 litri) e potenza bassa.

### PC04: Porsche 911 Carrera 4 (964), 1989

**Carattere.** Motore a sbalzo dietro ma quattro ruote motrici, 31% davanti e 69% dietro, con frizioni centrale e posteriore comandate dall'elettronica dell'ABS [F56]. Di norma sottosterza; alzando il gas l'auto ruota, senza il vecchio effetto pendolo [F56]. Esce dalle curve lente meglio di tutte le stradali a due ruote motrici [S].

**Strumenti.** Cinque quadranti. Tachimetro a 300 km/h; contagiri con zona rossa da 6800 a 7600 [F56]. Lo spoiler si alza da solo a circa 80 km/h [F56].

**Discordanze.**
- 0-100: 5,7 s [F57] o 5,9 [F56]; Car and Driver 5,1 s sullo 0-60 mph [F65].
- Inizio della zona rossa: 6700 [F58] o 6800 [F56].
- Massa: 1450 [F56], 1460 [F65], 1475 kg [F58].
- Larghezza: 1795 mm [F57], probabilmente con gli specchi, contro 1652 [F59]. Scelta la seconda.

**Rapporti incerti.** Seconda e terza sono del cambio G64/00 [F60]; prima, quarta, quinta e retromarcia sono prese dalla Carrera 2 e segnate [S].

**Scheda del gioco.** «3600cc 250 HP 5.8 161»: corretta.

### PMIN: March 90P-Porsche IndyCar, 1989-90

**Carattere.** La più leggera e la più violenta: circa 740 CV per 850 kg. V8 turbo a metanolo che vive fra 8000 e 11.500 giri; sotto i 5000 è vuoto. Carico enorme, corsa minima delle sospensioni, sterzo corto: sui dossi e fuori pista è inguidabile, com'è giusto. Sono deduzioni dai dati, non impressioni di guida pubblicate [S].

**Strumenti.** Nessuna descrizione trovata. Proposta [S]: contagiri a 13.000 come strumento principale, pressione del turbo, pressione e temperatura dell'olio, temperatura dell'acqua.

**Assetto dichiarato.** Ali da circuito stradale. I 360 km/h noti sono da superovale [F66]; con il carico da stradale il calcolo dà circa 302.

**Discordanze.**
- Potenza e coppia dichiarate, 551 kW a 11.200 e 465 Nm a 8500 [F66], non stanno insieme: a 11.200 servirebbero 470 Nm. Rispettata la coppia, la potenza resta sotto dell'1,5%.
- Un'altra fonte indica 725 CV [F68].
- Passo: 2,80 o 2,85 m [F66].

**Stime pesanti.** L'aerodinamica è presa da una Galmer del 1992 [F67], due anni più moderna, e ridotta un po'. Rapporti, ripartizione del peso e limitatore sono [S].

**Scheda del gioco.** «2649cc 720 HP 2.3 230»: cilindrata esatta, potenza plausibile, 230 mph da superovale.

### VETT: Chevrolet Corvette ZR-1, 1990

**Carattere.** Tanta gomma, peso diviso a metà, stabile e precisa [F74]. Coppia da V8 in basso e allungo da corsa: la seconda serie di iniettori entra verso i 3500 giri [F74]. La sesta (0,50) è solo di riposo: la velocità massima si fa in quinta.

**Strumenti.** Velocità in cifre digitali, contagiri a lancetta e quattro strumenti piccoli a lancetta: la plancia nuova del 1990, vedi [12_interni.md](12_interni.md); una chiave toglie circa 100 CV [F74]. Zona rossa a 7200 [F75]. Fondo scala del contagiri non trovato: proposta 8000 [S].

**Discordanze.**
- Rapporto finale: 3,45 [F71] contro 3,33 del sei marce normale [F69]. Scelto 3,45.
- Velocità massima: 283 km/h misurati da Car and Driver [F72], circa 290 per ams [F74]. Scelta la misura; il calcolo dà 290.
- Aderenza laterale: 0,94 g per Road & Track, non più di 0,89 per Car and Driver [F73]. Scelto 0,94.
- Regime di potenza massima: 5800 o 6000 giri secondo la scheda. Scelto 6000.

**Scheda del gioco.** «5727cc 375 HP 4.9 172»: corretta; 172 mph è un po' poco (176 misurati).

## Valori più incerti

1. **Jaguar, Porsche 962 e March:** rapporti del cambio, gomme, limitatori, distribuzione aerodinamica fra gli assi, prestazioni da fermo.
2. **Porsche 962:** cx ricavato dalla velocità, quindi nessuna conferma indipendente.
3. **LM002:** prime quattro marce, riduttore, cx e area.
4. **Tutte:** inerzia del motore, altezza del baricentro, frequenze e smorzamento delle sospensioni, barre, mu e sensibilità al carico, aderenza su terra, erba e ghiaccio, costanti del turbo. Nessuno di questi valori ha una fonte.
5. **Limitatori** di Audi, Countach, Lancia, LM002 e Carrera 4: stimati dalla velocità massima o dalla zona rossa.
6. **Frenata e tenuta laterale** di Lancia e LM002, tenuta laterale di Audi e GTO, frenata della ZR-1: stime. Quella della Carrera 4 viene da una 964 di versione non precisata.

## Fonti

«Letta» significa pagina aperta; «estratto» significa solo riassunto del motore di ricerca.

1. **[F1]** Acura News, scheda tecnica NSX 1991, letta. <https://acuranews.com/en-US/releases/release-ff6633ebcc698302413a3d004c34ca74-1991-acura-nsx-specifications>
2. **[F2]** FastestLaps, Honda NSX 3.0 (commenti che riportano Car and Driver 1991 e Quattroruote 1991), estratto. <https://fastestlaps.com/models/honda-nsx-3-0>
3. **[F3]** AutoZine, Honda NSX, letta. <https://autozine.org/Archive/Honda/classic/NSX.html>
4. **[F4]** auto motor und sport, prova Audi Sport quattro, letta. <https://www.auto-motor-und-sport.de/test/audi-sport-quattro-1983/>
5. **[F5]** auto motor und sport, dati tecnici Audi Sport quattro, letta. <https://www.auto-motor-und-sport.de/test/audi-sport-quattro-1983/technische-daten/>
6. **[F6]** Ultimate Specs, Audi quattro Sport, letta. <https://www.ultimatespecs.com/car-specs/Audi/222/Audi-Quattro-Sport.html>
7. **[F7]** Supercars.net, 1984 Audi Sport quattro, letta. <https://www.supercars.net/blog/1984-audi-sport-quattro/>
8. **[F8]** Supercar Nostalgia, Audi quattro Sport, letta. <https://supercarnostalgia.com/blog/audi-quattro-sport>
9. **[F9]** Motor Sport, maggio 1984, "Quattro Sport, for short", letta. <https://www.motorsportmagazine.com/archive/article/may-1984/30/quattro-sport-for-short/>
10. **[F10]** MotorMatchup, Audi Sport Quattro 1984, estratto. <https://www.motormatchup.com/catalog/Audi/Sport-Quattro/1984/Coupe>
11. **[F11]** LamboCars, Countach 25th Anniversary, letta. <https://www.lambocars.com/countach-25th-anniversary-specs-performance/>
12. **[F12]** Supercars.net, Countach 25th Anniversario 1988-1990, letta. <https://www.supercars.net/blog/?p=217053>
13. **[F13]** Supercar Nostalgia, Countach 25th Anniversary, letta. <https://supercarnostalgia.com/blog/lamborghini-countach-25th-anniversary>
14. **[F14]** countach.ch, tabella storica dei modelli, letta. <https://countach.ch/History/index.html>
15. **[F15]** AutoZine, Lamborghini Countach, letta. <https://autozine.org/Archive/Lamborghini/classic/Countach.html>
16. **[F16]** Ultimatecarpage, Countach 25th Anniversary, letta. <https://www.ultimatecarpage.com/spec/2482/Lamborghini-Countach-25th-Anniversary.html>
17. **[F17]** Automobile-Catalog, Countach 25th Anniversary 1989, estratto. <https://www.automobile-catalog.com/car/1989/1371320/lamborghini_countach_25th_anniversary.html>
18. **[F18]** 0-60specs, Countach (Car and Driver 1987, Motor Trend 1990), estratto. <https://0-60specs.com/lamborghini/countach-0-60-times>
19. **[F19]** FastestLaps, Countach 5000 QV, estratto. <https://fastestlaps.com/models/lamborghini-countach-5000-qv>
20. **[F20]** Supercars.net, Countach LP5000 S (rapporti della versione precedente), estratto. <https://www.supercars.net/blog/?p=218103>
21. **[F21]** Zwischengas, nota sugli strumenti della Countach, estratto. <https://www.zwischengas.com/en/blog/2021/05/29/Ikonenmaterial.html>
22. **[F22]** Supercar Nostalgia, Ferrari 288 GTO, letta. <https://supercarnostalgia.com/blog/ferrari-288-gto>
23. **[F23]** Ultimate Specs, Ferrari 288 GTO, letta. <https://www.ultimatespecs.com/car-specs/Ferrari/474/Ferrari-288-GTO.html>
24. **[F24]** FerrariChat, tabella della prova Car and Driver, settembre 1985, estratto. <https://www.ferrarichat.com/forum/threads/ferrari-288-gto.164148/page-201>
25. **[F25]** MotorMatchup, Ferrari 288 GTO 1985, estratto. <https://www.motormatchup.com/catalog/Ferrari/288-GTO/1985/Coupe>
26. **[F26]** AutoZine, Ferrari 288 GTO, letta. <https://autozine.org/Archive/Ferrari/classic/288GTO.html>
27. **[F27]** Sbrace Engineering, Ferrari GTO (pneumatici), estratto. <https://sbraceengineering.co.uk/ferrari-service/ferrari-models-1980-to-1989/ferrari-gto/>
28. **[F28]** 0-60specs, 288 GTO (Road & Track), estratto. <https://www.0-60specs.com/index.php/ferrari/288-gto-0-60-times>
29. **[F29]** Motor Sport, marzo 1988, IMSA Daytona 24 Ore, letta. <https://www.motorsportmagazine.com/archive/article/march-1988/8/imsa/>
30. **[F30]** Mulsanne's Corner, dati aerodinamici Jaguar XJR-9 1988, letta. <http://www.mulsannescorner.com/aerodatabasejaguarxjr-9.html>
31. **[F31]** evo, anatomia della Jaguar XJR-9, letta. <https://www.evo.co.uk/jaguar/202674/jaguar-xjr-9-the-anatomy-of-a-group-c-racer>
32. **[F32]** Ultimatecarpage, Jaguar XJR-9 LM, letta. <https://www.ultimatecarpage.com/spec/764/Jaguar-XJR-9-LM.html>
33. **[F33]** Wikipedia, Jaguar XJR-9, letta. <https://en.wikipedia.org/wiki/Jaguar_XJR-9>
34. **[F34]** Motor Sport, giugno 2006, Jaguar XJR-9 (T. Southgate), letta. <https://www.motorsportmagazine.com/archive/article/june-2006/44/jaguar-xjr-9>
35. **[F35]** Motor Sport, Jaguar Heroes, aerodinamica XJR e 962, letta. <https://motorsportmagazine.com/special-article/jaguar-heroes/75/aerodynamic-innovations-how-jaguars-xjr-outsmarted-the-porsche-962>
36. **[F36]** Motor Sport, giugno 1989, Delta HF integrale 16v, letta. <https://www.motorsportmagazine.com/archive/article/june-1989/74/staying-one-step-ahead>
37. **[F37]** Supercars.net, 1989 Lancia Delta HF Integrale 16V, letta. <https://www.supercars.net/blog/1989-lancia-delta-hf-integrale-16v/>
38. **[F38]** Supercar Nostalgia, Delta HF Integrale 16V, letta. <https://supercarnostalgia.com/blog/lancia-delta-hf-integrale-16v>
39. **[F39]** Ultimate Specs, Lancia Delta Integrale 16v, letta. <https://www.ultimatespecs.com/car-specs/Lancia/7657/Lancia-Delta-Integrale-16v.html>
40. **[F40]** AutoZine, Lancia Delta, letta. <https://autozine.org/Archive/Lancia/classic/Delta.html>
41. **[F41]** Automobile-Catalog, Delta HF Integrale 16V ed Evoluzione, estratto. <https://www.automobile-catalog.com/car/1991/1379210/lancia_delta_hf_integrale_16v.html>
42. **[F42]** LamboCars, LM002, letta. <https://www.lambocars.com/lm002-specs-performance/>
43. **[F43]** Supercar Nostalgia, Lamborghini LM002, letta. <https://supercarnostalgia.com/blog/lamborghini-lm002>
44. **[F44]** Auto-Data, LM002 5.2 450 CV, letta. <https://www.auto-data.net/en/lamborghini-lm002-5.2-450hp-3084>
45. **[F45]** AutoZine, LM002 (prova Car and Driver), letta. <https://blog.autozine.org/Archive/Lamborghini/classic/LM002.html>
46. **[F46]** Carfolio, LM002 1986, estratto. <https://www.carfolio.com/lamborghini-lm002-39325>
47. **[F47]** 0-60specs, LM002 (Car and Driver 1987), letta. <https://www.0-60specs.com/lamborghini/lm002-0-60-times>
48. **[F48]** Automobile-Catalog, LM-002 1990, estratto. <https://www.automobile-catalog.com/car/1990/1371395/lamborghini_lm-002.html>
49. **[F49]** Stuttcars, ricerca sulla Porsche 962, letta. <https://www.stuttcars.com/porsche-model-research/porsche-962-research/>
50. **[F50]** Ultimatecarpage, Porsche 962C, letta. <https://www.ultimatecarpage.com/spec/754/Porsche-962C.html>
51. **[F51]** Mulsanne's Corner, dati aerodinamici Joest-Porsche 962 1993, letta. <http://www.mulsannescorner.com/aerodatabasejoestporsche962.html>
52. **[F52]** Motor Sport, febbraio 2018, aerodinamica della 956, letta. <https://www.motorsportmagazine.com/archive/article/february-2018/80/may-downforce-be-you>
53. **[F53]** Motor Sport, marzo 2021, prova della 962C ufficiale, letta. <https://www.motorsportmagazine.com/archive/article/march-2021/68/driving-the-ultimate-factory-porsche-962c>
54. **[F54]** Wikipedia, Porsche 962, letta. <https://en.wikipedia.org/wiki/Porsche_962>
55. **[F55]** Motor Sport, novembre 1987, abitacolo della 962C, estratto. <https://www.motorsportmagazine.com/archive/page/november-1987/28>
56. **[F56]** Motor Sport, gennaio 1989, Porsche 911 Carrera 4, letta. <https://www.motorsportmagazine.com/archive/page/january-1989/50>
57. **[F57]** Ultimate Specs, Porsche 911 (964) Carrera 4, letta. <https://www.ultimatespecs.com/car-specs/Porsche/3565/Porsche-911-Coupe-(964-series)-Carrera-4.html>
58. **[F58]** Ultimatecarpage, Porsche 911 Carrera 4 Coupe, letta. <https://www.ultimatecarpage.com/spec/7008/Porsche-911-Carrera-4-Coupe.html>
59. **[F59]** auto motor und sport, dati tecnici 911 (964), cambio della Carrera 2, letta. <https://www.auto-motor-und-sport.de/oldtimer/porsche-911-964-1988/technische-daten/>
60. **[F60]** Rennlist, confronto fra i rapporti G64/00 e G50/03, estratto. <https://rennlist.com/forums/964-forum/515280-964-gearing-different-from-993-a.html>
61. **[F61]** Rennlist, Cx e area frontale della 964 (da P. Frère, Porsche 911 Story), estratto. <https://rennlist.com/forums/964-forum/20108-964-frontal-area-and-cd.html>
62. **[F62]** Rennlist, prova Car and Driver 1992 di una 964 (versione non precisata), estratto. <https://rennlist.com/forums/964-forum/116560-1992-car-and-driver-article-2.html>
63. **[F63]** Rennlist, ripartizione dei pesi misurata su 964, estratto. <https://rennlist.com/forums/964-forum/319514-964-weight-distribution.html>
64. **[F64]** Porsche Classic, 911 tipo 964, letta. <https://www.porsche.com/germany/accessoriesandservice/classic/models/964/964/>
65. **[F65]** AutoZine, Porsche 911, letta. <https://www.autozine.org/Archive/Porsche/classic/911.html>
66. **[F66]** Wikipedia, Porsche 2708, letta. <https://en.wikipedia.org/wiki/Porsche_2708>
67. **[F67]** Mulsanne's Corner, dati aerodinamici Galmer G92 1992, letta. <http://www.mulsannescorner.com/aerodatabasegalmerg92.html>
68. **[F68]** Going Places, agosto 2021, March 90P (725 CV), estratto. <https://issuu.com/goingplaces2/docs/august_2021_going_places_/s/12930005>
69. **[F69]** CorvSport, specifiche Corvette 1990, letta. <https://www.corvsport.com/1990-corvette-specifications/>
70. **[F70]** Ultimate Specs, Corvette C4 ZR-1, letta. <https://www.ultimatespecs.com/car-specs/Chevrolet/16579/Chevrolet-Corvette-C4-ZR-1.html>
71. **[F71]** MotorMatchup, Corvette ZR-1 1990, estratto. <https://www.motormatchup.com/catalog/Chevrolet/Corvette/1990/ZR_1-2DR-Coupe>
72. **[F72]** AutoZine, Chevrolet Corvette (Car and Driver, Motor Trend), letta. <https://www.autozine.org/Archive/GM/classic/Corvette.html>
73. **[F73]** Jalopnik, aderenza laterale delle Corvette (Road & Track), letta. <https://www.jalopnik.com/2301787/chevrolet-corvette-skidpad-grip-ranked-best-to-worst/>
74. **[F74]** auto motor und sport, Corvette ZR-1 (C4), letta. <https://www.auto-motor-und-sport.de/oldtimer/chevrolet-corvette-zr1-c4-1990-1995/>
75. **[F75]** Corvette Action Center, specifiche LT5, estratto. <https://corvetteactioncenter.com/specs/c4/zr1/lt5specs.html>
76. **[F76]** Automobile-Catalog, Corvette ZR-1 1990, estratto. <https://www.automobile-catalog.com/car/1990/463655/chevrolet_corvette_zr-1.html>
