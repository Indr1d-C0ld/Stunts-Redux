# Assetto: che cosa si regola, che cosa cambia, da dove vengono i numeri

Regolazioni delle undici auto nel garage. 24 dicembre 2026.

**Come leggere i numeri.** [A1], [A2]... rimandano alle fonti in fondo; [A8e] vuol dire letto solo nel riassunto di un motore di ricerca, quindi meno sicuro. [C] è calcolato, [S] è una stima ragionata.

## L'idea

Un'auto è una scheda di numeri, e la fisica legge solo quella. L'assetto è un elenco di scatti rispetto alla serie, e una sola funzione lo applica: `regola(scheda, assetto)` restituisce un'altra scheda. Fisica, danni, disegno e telemetria non sanno che esiste un assetto: vedono un'auto con altre molle.

Ne seguono tre cose:

- **Senza regolazioni non cambia niente**, bit per bit: `regola` restituisce la scheda com'era. Lo controlla una prova.
- **Niente numeri magici.** Nessuna voce dice "più tenuta": una barra più dura sposta carico, e la tenuta che ne viene la calcola la fisica.
- **Quello che si legge è misurato.** La tabella della schermata fa davvero correre l'auto sul piazzale: accelerazione, frenata, curve da 60 e 200 metri, terra, neve, caduta, uscita di curva. Le stesse prove del comando `banco assetto`.

## Le voci

I campi sono quelli soliti di quel tipo d'auto; ogni scheda li può cambiare o togliere. Sono scelte nostre [S]: di campi veri pubblicati ne abbiamo trovati pochissimi.

| Voce | Scatto | Stradali | Fuoristrada | Corsa | Che cosa tocca nel modello |
|---|---|---|---|---|---|
| Pressione, davanti e dietro | 0,05 bar | −0,6 +0,8 | −1,6 +0,8 | −0,4 +0,5 | molla della gomma, deriva, rotolamento, presa a caldo, presa sul molle, calore |
| Campanatura | 0,25° | −3 +1 | −1,5 +1 | −2 +2 | presa in curva e sul dritto |
| Convergenza | 0,05° | ±0,5 | ±0,5 | ±0,4 | angolo delle ruote a riposo |
| Incidenza dello sterzo | 0,5° | −2 +3 | −1 +2 | ±3 | forza alle mani, inclinazione in sterzata |
| Altezza | 5 mm | −30 +40 | ±60 | −30 +40 | corsa disponibile, baricentro, centro di rollio, effetto suolo |
| Molle | 5% | −30 +80 | −30 +60 | −40 +60 | N/m alla ruota |
| Barre | 10% | −100 +150 | ±100 | −100 +200 | N/m, separati davanti e dietro |
| Peso incrociato | 0,5% | no | no | ±3 | precarico delle due diagonali |
| Compressione, estensione | 10% | −40 +80 | −40 +60 | −40 +80 | Ns/m, in salita e in discesa |
| Ripartizione dei freni | 1% | −12 +10 | −12 +10 | −12 +10 | quota davanti |
| Forza dei freni | 5% | −20 +25 | −20 +25 | −20 +25 | coppia massima |
| Rapporto finale | 2% | −12 +18 | −12 +18 | ±16 | trasmissione |
| Singole marce | 2% | no | no | ±12 | trasmissione |
| Blocco dei differenziali | 5% | se ci sono | se ci sono | dietro | quota di blocco |
| Ali | 1° | se ci sono | no | se ci sono | carico e resistenza, col braccio di leva: ciò che carica dietro alleggerisce davanti |
| Turbo | 0,05 bar | −0,3 +0,3 | no | −0,4 +0,4 | coppia dove la turbina gira, ritardo, calore |
| Benzina | 5 litri | da quasi vuoto a pieno | | | massa, dove sta il serbatoio |

A queste si aggiungono le voci **solo sue**: da due a quattro scelte per auto, che le altre non hanno.

### Le regole che le tengono insieme

- **Molle, barre e ammortizzatori contano in N/m e Ns/m**, non in frazioni: cambiando la molla, barra e ammortizzatore restano quelli che erano. Per questo una molla molto più dura con l'ammortizzatore di serie balla, come succede davvero.
- **Il peso in più schiaccia le molle.** Il pieno abbassa l'auto dalla parte del serbatoio.
- **Il raffreddamento non cresce con la potenza.** Alzare il turbo scalda, e in una gara lunga si paga.
- **I rapporti restano in ordine**: ogni marcia è almeno il 3% più lunga della precedente.
- **Un innesto a denti non si regola**: o è chiuso o è aperto.

## Le gomme

| Che cosa | Modello | Da dove |
|---|---|---|
| Molla verticale | 20% carcassa, 80% aria: +10% di pressione, +8% di rigidezza | formula di Rhyne: +8,5-9% [A19] |
| Deriva | rigidezza ∝ pressione^0,5: +20%, +9,5% | +10% per +20% misurato su una estiva sportiva [A20] |
| Rotolamento | ∝ pressione^−0,4 | formula Michelin [A21] |
| Presa a caldo | massima alla pressione giusta a caldo, cala col quadrato dell'errore | la fonte dice "non dominante" e senza tendenza chiara [A20]: il peso (0,5) è nostro [S] |
| Da freddo a caldo | gas perfetto a volume costante: 2,3 bar a 20 °C diventano 2,98 a 80 °C | [C]; di solito 0,3-0,8 bar in più [A22] |
| Sul molle | sgonfiando, la presa su terra, neve ed erba sale fino al 13% | trazione su sabbia da 2 a 1 bar: +8-13% [C] con l'equazione di [A23] |
| Campanatura | in curva la presa è massima se la ruota esterna pende di due gradi; sul dritto se è diritta | forma e pesi nostri [S] |

La formula della deriva si inverte a carico basso [A20]: qui non è simulato, ed è un limite dichiarato.

## Le undici auto

| Auto | Solo sue | Assetti pronti | Che cosa è documentato |
|---|---|---|---|
| **NSX** | allestimento alla NSX-R, ABS | Suzuka · Strada bagnata di foglie · Autostrada | gomme 2,28 e 2,76 bar [A1]; finale 4,235 della NSX-R contro 4,06 [A2] |
| **Sport quattro** | blocchi, ABS, gomme, piastra | Pikes Peak · Montecarlo di notte · Contro il sottosterzo | 1,03 bar [A4]; ABS che si toglie [A5]; i due comandi dei blocchi sono della Ur-quattro [A3] |
| **Countach** | ala, prese dei radiatori | Manifesto in camera · Trecento all'ora · Tornanti | ala a richiesta [A6]; almeno 16 km/h persi, ma misurati sulla LP400 S [A24]. Qui ne perde 12-16 secondo l'assetto |
| **288 GTO** | scambiatori, carrozzeria alla Evoluzione, turbine | Gruppo B · Senza schiaffi · Nardò | 0,8 bar [A7]; 1,4 bar per la Evoluzione [A8e] |
| **XJR-9** | carrozzeria Daytona, sprint o Le Mans; gomme | Sarthe · Mille chilometri · Fuori pista | carico e resistenza delle tre configurazioni [A12] |
| **Delta** | gomme, overboost, giunto centrale, piastra | Sanremo, terra · Sanremo, asfalto · Turini | 1,0 bar e overboost a 1,2, misurati su una del 1992 [A9]; 47/53 [A25] |
| **LM002** | ridotte, differenziali, gomme, protezioni | Rub' al-Khali · Hollywood Boulevard · Trampolino | 1,5, 1,7 o 1,9 bar secondo il carico [A10e]; due battistrada, e si viaggia quasi sgonfi [A11] |
| **962** | coda, differenziale, gomme | Qualifica · Hunaudières · Col tubo rigido | rotella del turbo [A26]; 1,2 bar, ponte rigido e barre a lama [A14]; campo della rotella da un lettore [A15] |
| **Carrera 4** | blocchi PDAS, spoiler, allestimento da coppa | Coppa Carrera · Passo Rolle a gennaio · Non si gira più | 2,5 e 3,0 bar [A16e]; il blocco si toglie da solo sopra i 40 km/h [A27] |
| **March** | ali da cittadino o da grande ovale, gomme | Cinquecento miglia · Long Beach · Marciapiedi | 45 pollici di mercurio, fonte debole [A17e] |
| **Corvette** | ammortizzatori FX3, chiave del custode, ABS | Autocross del parcheggio · Interstate · Drag strip | 2,41 bar [A18]; tre posizioni e chiave del custode [A28], con potenze discordi: 200 o 250 CV |

**Pressioni delle gomme non trovate** per 288 GTO, Countach, Delta, Sport quattro, XJR-9, 962 e March: sono stime [S]. Non trovati nemmeno i valori ufficiali di campanatura, convergenza, molle e altezza da gara: quelli di serie vengono dal [documento sul telaio](05_telaio_e_sospensioni.md), i campi sono nostri.

Le ali: la 962 Joest passando dalla massima efficienza al massimo carico guadagna 1,5 kg per ogni kg di resistenza [A13]. Qui la 962 ne guadagna 1,7, la XJR-9 due. Il cambio di carrozzeria completo rende molto di più, circa 5 a 1 [A12], e nel gioco infatti è una scelta e non un cursore.

## Quanto cambiano davvero

Differenze rispetto alla serie, misurate con `banco assetto SIGLA pronti`. Negativo è meglio per tempi, frenata, rollio e traverso.

| Auto, assetto | 0-100 | Massima | Frenata da 100 | Curva da 60 m | Curva da 200 m | Terra | Rollio a 1 g | Traverso |
|---|---|---|---|---|---|---|---|---|
| NSX, Suzuka | +0,00 s | −0,0 km/h | +0,3 m | +0,019 g | +0,022 g | +0,001 g | −0,31° | +0,1° |
| NSX, Strada bagnata di foglie | +0,02 s | −0,3 km/h | +0,2 m | −0,019 g | −0,024 g | +0,005 g | +0,58° | +0,1° |
| NSX, Autostrada | +0,07 s | +0,9 km/h | +0,0 m | +0,009 g | +0,015 g | −0,007 g | −0,06° | −0,3° |
| Sport quattro, Pikes Peak | +0,07 s | −0,4 km/h | +2,4 m | −0,060 g | −0,059 g | +0,041 g | +0,25° | +0,6° |
| Sport quattro, Montecarlo di notte | +0,23 s | −0,7 km/h | +7,8 m | −0,161 g | −0,151 g | −0,024 g | +1,29° | +1,7° |
| Sport quattro, Contro il sottosterzo | −0,00 s | +0,0 km/h | +0,9 m | +0,028 g | +0,026 g | +0,003 g | −0,37° | +0,0° |
| Countach, Manifesto in camera | +0,03 s | −11,6 km/h | −0,1 m | +0,009 g | +0,005 g | −0,001 g | −0,00° | +0,1° |
| Countach, Trecento all'ora | −0,01 s | +1,9 km/h | −0,0 m | +0,006 g | +0,011 g | −0,005 g | −0,08° | +0,7° |
| Countach, Tornanti | +0,01 s | −15,9 km/h | +0,2 m | +0,026 g | +0,021 g | +0,001 g | +0,03° | +1,4° |
| 288 GTO, Gruppo B | −0,05 s | +7,3 km/h | −0,4 m | +0,014 g | +0,032 g | +0,002 g | −0,61° | +1,9° |
| 288 GTO, Senza schiaffi | +0,02 s | −6,7 km/h | +0,0 m | −0,012 g | −0,009 g | −0,002 g | +0,26° | −0,1° |
| 288 GTO, Nardò | −0,01 s | +10,9 km/h | −0,0 m | +0,007 g | +0,011 g | −0,005 g | −0,05° | −0,7° |
| XJR-9, Sarthe | +0,04 s | +39,1 km/h | +0,9 m | −0,138 g | −0,684 g | −0,022 g | +0,08° | −0,5° |
| XJR-9, Mille chilometri | −0,00 s | −24,6 km/h | −0,5 m | +0,113 g | +0,293 g | +0,007 g | −0,35° | +0,1° |
| XJR-9, Fuori pista | +0,43 s | +0,0 km/h | +3,7 m | −0,192 g | −0,349 g | +0,078 g | +0,49° | +1,4° |
| Delta, Sanremo, terra | +0,10 s | −1,0 km/h | +3,2 m | −0,067 g | −0,061 g | +0,032 g | +0,23° | +0,4° |
| Delta, Sanremo, asfalto | +0,00 s | +0,0 km/h | −0,3 m | +0,032 g | +0,031 g | +0,005 g | −0,83° | −0,1° |
| Delta, Turini | +0,04 s | −0,5 km/h | +7,0 m | −0,146 g | −0,134 g | −0,030 g | +1,19° | +1,2° |
| LM002, Rub' al-Khali | +0,39 s | −2,6 km/h | +3,0 m | −0,150 g | −0,153 g | +0,033 g | +1,04° | +2,2° |
| LM002, Hollywood Boulevard | −0,03 s | +0,7 km/h | −0,5 m | +0,024 g | +0,026 g | −0,008 g | −1,43° | −0,3° |
| LM002, Trampolino | −0,18 s | +3,3 km/h | +0,2 m | +0,004 g | −0,002 g | +0,001 g | −0,51° | +0,2° |
| 962, Qualifica | −0,03 s | +7,3 km/h | +0,3 m | −0,005 g | +0,004 g | −0,000 g | −0,29° | +0,6° |
| 962, Hunaudières | +0,07 s | +20,7 km/h | +0,4 m | +0,002 g | −0,053 g | −0,001 g | +0,06° | −0,3° |
| 962, Col tubo rigido | +0,00 s | −0,5 km/h | −0,1 m | +0,068 g | +0,054 g | +0,007 g | −0,21° | +0,6° |
| Carrera 4, Coppa Carrera | −0,61 s | +0,5 km/h | −0,1 m | +0,030 g | +0,038 g | +0,007 g | −1,10° | −0,1° |
| Carrera 4, Passo Rolle a gennaio | +0,01 s | −0,5 km/h | +0,6 m | −0,045 g | −0,049 g | +0,008 g | +1,13° | +0,3° |
| Carrera 4, Non si gira più | +0,01 s | −0,3 km/h | −0,0 m | −0,008 g | −0,007 g | −0,001 g | −0,11° | −0,2° |
| March, Cinquecento miglia | +0,09 s | +51,8 km/h | +1,3 m | −0,136 g | −0,806 g | −0,018 g | +0,10° | −2,3° |
| March, Long Beach | −0,01 s | −11,1 km/h | −0,3 m | +0,058 g | +0,203 g | +0,002 g | +0,02° | +0,3° |
| March, Marciapiedi | −0,04 s | +0,5 km/h | +0,2 m | −0,008 g | −0,082 g | −0,002 g | +0,25° | −0,2° |
| Corvette, Autocross del parcheggio | +0,00 s | +0,0 km/h | +0,5 m | +0,044 g | +0,043 g | +0,006 g | −0,27° | +0,8° |
| Corvette, Interstate | +0,01 s | −0,2 km/h | +0,2 m | −0,012 g | −0,017 g | +0,004 g | +0,59° | −0,1° |
| Corvette, Drag strip | −0,46 s | +0,2 km/h | −0,1 m | −0,004 g | −0,004 g | −0,001 g | +0,01° | −3,6° |

Come si legge: "Sarthe" dà 39 km/h in più alla Jaguar e le toglie un terzo della tenuta nelle curve veloci. "Montecarlo di notte" monta gomme chiodate: 0,7 s in meno sulla neve da 0 a 60, quasi otto metri in più per fermarsi sull'asfalto. "Coppa Carrera" pesa meno, e si vede in accelerazione.

Il **traverso** è l'angolo massimo a cui arriva il retro dando tutto il gas in uscita da una curva di 50 m, senza aiuti. L'abbiamo aggiunto quando la 962 "col tubo rigido" sembrava migliore in tutto: una misura mancava.

## Si guidano davvero?

Il pilota automatico ha corso con tutti e 33 su tutte e 41 le piste, con i danni reali accesi: 1353 arrivi su 1353, 1281 giri senza un errore. Piste pulite su 41:

| Auto | Di serie | Assetti pronti |
|---|---:|---|
| NSX | 39 | Suzuka 34 · Strada bagnata di foglie 39 · Autostrada 35 |
| Sport quattro | 40 | Pikes Peak 41 · Montecarlo di notte 40 · Contro il sottosterzo 39 |
| Countach | 39 | Manifesto in camera 38 · Trecento all'ora 36 · Tornanti 36 |
| 288 GTO | 39 | Gruppo B 40 · Senza schiaffi 41 · Nardò 39 |
| XJR-9 | 41 | Sarthe 41 · Mille chilometri 41 · Fuori pista 41 |
| Delta | 39 | Sanremo, terra 41 · Sanremo, asfalto 38 · Turini 41 |
| LM002 | 40 | Rub' al-Khali 33 · Hollywood Boulevard 39 · Trampolino 41 |
| 962 | 41 | Qualifica 34 · Hunaudières 41 · Col tubo rigido 38 |
| Carrera 4 | 33 | Coppa Carrera 33 · Passo Rolle a gennaio 39 · Non si gira più 39 |
| March | 41 | Cinquecento miglia 40 · Long Beach 41 · Marciapiedi 41 |
| Corvette | 41 | Autocross del parcheggio 41 · Interstate 39 · Drag strip 41 |

Due cose imparate così:

- **"Trampolino"** nella prima versione aveva 50 mm di altezza e le piastre da 70 kg: 37 piste pulite, peggio della serie. Con quel peso la LM002 non arrivava in cima alle rampe. Via le piastre, 30 mm e il rapporto più corto del 4%: 41 su 41.
- **"Rub' al-Khali"** sull'asfalto perde un quarto della tenuta e sbaglia gli slalom. È un assetto da sabbia e lo resta: ora lo dice la sua nota.

"Non si gira più" porta la 911 da 33 a 39 piste pulite: il difetto dell'auto si cura con l'assetto, non con la fisica.

## Il capomeccanico

Dieci sintomi ("In curva allarga", "Dopo i salti rimbalza", "Manca spunto"...) e per ognuno una ricetta di poche voci, adattata a quello che l'auto ha davvero: chi non ha ali non riceve consigli sulle ali. Prima di accettare si vedono le misure dell'auto col consiglio montato.

Una prova controlla che ogni consiglio curi il suo sintomo su tutte e undici. Due casi vanno detti:

- **"Slitta in uscita di curva"** serve alle auto a trazione posteriore che slittano; su quelle integrali cambia quasi nulla, perché non slittano.
- **"Manca spunto"** sulla Corvette non guadagna: è la presa a limitarla, non il rapporto. La schermata lo mostra.

## I file

Tutto testo, nella cartella dei dati del giocatore (`~/.local/share/melchior/stunts`):

| | |
|---|---|
| `assetti/SIGLA/in_uso.txt` | quello montato adesso |
| `assetti/SIGLA/NOME.txt` | quelli salvati, da tenere o da dare ad altri |
| `assetti/SIGLA/primati/PISTA.txt` | l'assetto con cui è stato fatto il primato |
| `assetti/cestino/` | quelli tolti: niente si cancella davvero |

I file portano misure fisiche rispetto alla serie ("molle_ant = 20", per cento), non numeri di scatti. Un file con voci che l'auto non ha, o fuori campo, si apre lo stesso: il gioco riporta al limite e dice che cosa ha cambiato.

## I primati

Tre classifiche che non si mescolano mai: auto di serie, auto con assetto, auto cambiata da una mod. Un solo scatto diverso dalla serie basta per passare nella seconda. I tempi dell'autore, i sei avversari, la dimostrazione e i collaudi del cantiere usano sempre l'auto di serie.

## Fonti

Consultate il 24 dicembre 2026.

- [A1] tirepressure.com, Acura NSX 1991 — https://tirepressure.com/1991-acura-nsx-tire-pressure (sito terzo, non il manuale)
- [A2] Supercars.net, Honda NSX-R 1992 — https://www.supercars.net/blog/1992%E2%86%921995-honda-nsx-r/
- [A3] Supercar Nostalgia, Audi Ur-quattro — https://supercarnostalgia.com/blog/audi-quattro-ur
- [A4] Wikipedia, Audi Quattro — https://en.wikipedia.org/wiki/Audi_Quattro
- [A5] Motor Sport, maggio 1984 — https://www.motorsportmagazine.com/archive/article/may-1984/30/quattro-sport-for-short/
- [A6] Supercar Nostalgia, Countach 25° — https://supercarnostalgia.com/blog/lamborghini-countach-25th-anniversary
- [A7] Supercar Nostalgia, 288 GTO — https://supercarnostalgia.com/blog/ferrari-288-gto (0,8 senza unità: abbiamo inteso bar)
- [A8e] Supercar Nostalgia, 288 GTO Evoluzione — https://supercarnostalgia.com/blog/ferrari-288-gto-evoluzione
- [A9] Motor Sport, maggio 1992 — https://www.motorsportmagazine.com/archive/article/may-1992/44/simply-the-best-2/
- [A10e] Longstone Tyres, LM002 — https://www.longstonetyres.co.uk/classic-car-tyres/lamborghini/lamborghini-lm002.html
- [A11] Wikipedia, Lamborghini LM002 — https://en.wikipedia.org/wiki/Lamborghini_LM002
- [A12] Mulsanne's Corner, XJR-9 e XJR-12 — http://www.mulsannescorner.com/aerodatabasejaguarxjr-9.html, http://www.mulsannescorner.com/aerodatabasejaguarxjr-12.html
- [A13] Mulsanne's Corner, 962 Joest (1993) — http://www.mulsannescorner.com/aerodatabasejoestporsche962.html
- [A14] Motor Sport, febbraio 2018, 956 — https://www.motorsportmagazine.com/archive/article/february-2018/80/may-downforce-be-you
- [A15] Hooniverse, i comandi della 962 — https://www.hooniverse.com/porsche-962-driver-control-diagram-whos-in-control/ (il campo della rotella è nel commento di un lettore)
- [A16e] Michelin, 911 Carrera 4 (964) — https://www.michelin.com.my/auto/manufacturers/porsche/911-type-964/911-carrera-4 (ruote da 17")
- [A17e] Eat Healthy 365, Indycar 1990 — https://eathealthy365.com/performance-specs-of-a-1990-indy-car/ (fonte debole)
- [A18] Corvette Story, dati 1990 — https://corvettestory.com/specs/1990-Corvette-specs-options.php
- [A19] Formula di Rhyne — https://www.slideshare.net/slideshow/tire-load-capacitypptx/256784430
- [A20] Pressione e rigidezza di deriva — https://arxiv.org/pdf/2305.18422
- [A21] Resistenza al rotolamento, tesi Chalmers — https://odr.chalmers.se/bitstreams/88b7fc7d-c913-4ed3-a794-21c700f18add/download
- [A22] Performance Plus Tire, pressioni in pista — https://www.performanceplustire.com/Blog/track-tire-pressure-management
- [A23] Mason e altri, 2018, trazione sulla sabbia — https://www.cavs.msstate.edu/publications/docs/2018/05/15870Mason_et_al._2018_traction_wheel_sand_Terramechanics.pdf
- [A24] Wikipedia, Lamborghini Countach — https://en.wikipedia.org/wiki/Lamborghini_Countach
- [A25] Supercar Nostalgia, Delta integrale 16v — https://supercarnostalgia.com/blog/lancia-delta-hf-integrale-16v
- [A26] Motor Sport, luglio 2022, 956 e 962 — https://www.motorsportmagazine.com/archive/article/july-2022/80/porsches-le-mans-conquering-group-c-cars-driven-956-and-962-track-test
- [A27] Porsche Club GB, trazione della Carrera 4 — https://www.porscheclubgb.com/forum/threads/c4-awd-system.123831/ (forum)
- [A28] CorvSport, ZR-1 — https://www.corvsport.com/c4-zr1-corvette/
