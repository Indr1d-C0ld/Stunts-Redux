# Campionato e classifiche

Fatto il 24/12/2026. Il codice: `engine/nucleo/campionato`, `engine/app/gioco_{campionato,schermo_campionato,tappe,classifiche}`. I dati: `data/campionati`, `data/tempi/rivali.txt`.

## La regola

**Ogni tempo in classifica è stato guidato.** In una tappa corrono in sette: chi gioca, un avversario accanto e altri cinque che fanno la stessa strada in disparte, sul computer, mentre si guida. Stessa pista, stesso tempo, stessa ora, stessa fisica, stesse penalità. Nessuno viene estratto a sorte e nessuno rallenta per aspettare: se si va piano si arriva ultimi.

Le corse in disparte partono da un seme che dipende dalla stagione, dalla tappa e dal pilota. Ricominciando una tappa gli altri rifanno la stessa corsa: si può migliorare, non sperare che sbaglino.

## Una stagione

- Ci si iscrive a quanti campionati si vuole; ognuno si salva da solo e si riprende quando si vuole.
- Prima della tappa si può provare la pista quanto si vuole, regolare l'assetto (dove è ammesso) e scegliere chi avere accanto. All'inizio è il più vicino in classifica.
- Durante la corsa un riquadro dice la posizione vera e quanto manca a chi precede. Il confronto è punto per punto, ogni 50 metri di strada.
- Ricominciare costa una ripartenza, quando sono contate. Ritirarsi vale zero punti.
- Chiudere il gioco a corsa finita non perde il risultato; a metà corsa la partenza resta usata.
- Punti per posto, più quelli per la corsa pulita (nessuna rimessa). A pari punti contano i piazzamenti migliori, poi il tempo totale.
- Dopo ogni tappa il *Giornale dello stuntman* racconta com'è andata. Le frasi nascono dai risultati.

## I campionati del gioco

| | Livello | Tappe | Che cos'ha di suo |
|---|---|---|---|
| Coppa d'Esordio | 1 | 4 | qualunque auto, i rivali con la stessa |
| La Marcia degli Elefanti | 2 | 5 | tutti con la LM002, dove non passerebbe nessuno |
| Trofeo Gran Turismo | 2 | 7 | cinque stradali diverse, a ognuno la sua |
| Coppa delle Quattro Ruote | 3 | 7 | integrali su pioggia, neve e sabbia |
| Circo Volante | 4 | 7 | salti, giri della morte, avvitamenti |
| Il Trofeo dell'Ombrello | 4 | 7 | sette modi di bagnarsi |
| Notti di Durata | 4 | 6 | i prototipi, quasi sempre al buio |
| Undici Volanti | 5 | 11 | un'auto diversa a ogni tappa, il tempo a sorpresa |
| Mondiale Monoposto | 5 | 8 | la March per tutti, di serie |
| La Grande Stagione | 6 | 40 | tutte le piste su cui si può gareggiare |
| Cinque Gironi | 6 | 5 | le cinque piste Hell, una ripartenza in tutto |

Se ne costruiscono altri dal gioco, fino a sessanta tappe, su qualunque pista chiusa. Restano file di testo in `campionati/miei` e si mandano a un amico. Anche le mod possono portarne: la grammatica è in [MOD.md](../MOD.md).

## Le classifiche

`data/tempi/rivali.txt` contiene i tempi dei sei avversari con ognuna delle undici auto su tutte e 41 le piste: 2706 corse, tutte guidate dal banco e tutte arrivate in fondo, 103 con almeno una rimessa (`banco tempi`), sull'asciutto e con auto di serie. Tre pagine: per pista, per auto e generale. In quella generale ogni pista vale come una gara fra i tempi migliori.

I tempi fatti con un assetto o con un'auto cambiata da una mod si vedono, ma fuori classifica. Quelli sul bagnato non entrano.

Se cambia la fisica questi tempi vanno rifatti. È un calcolo lungo; una prova ne ricorre tre e avvisa se non tornano più.

## Che cosa ha detto il banco

`banco campionati` fa correre ogni stagione ai soli sei avversari.

Tutti e undici arrivano in fondo. Nella Grande Stagione, 40 tappe con la Countach, Skid Vicious ne vince 37 e Helen Wheels 3: 419 punti contro 306. In 240 corse, 15 hanno avuto almeno una rimessa.

- La gerarchia dell'originale resta: Skid Vicious vince quasi ovunque, di solito davanti a Helen Wheels. Solo ai Cinque Gironi finiscono a pari punti. È il carattere dei personaggi del 1990, non un difetto da nascondere: il campionato si gioca contro di lui, e chi comincia lotta per il podio.
- Nel Gran Turismo le auto sono assegnate perché le corse siano vicine: sulla stessa pista i primi quattro stanno quasi sempre in meno di trenta secondi.
- Nessun rivale corre con la LM002 quando gli altri hanno la Delta: era senza speranza.

## Un difetto trovato per strada

Fotografando una tappa è saltato fuori un obiettivo dato per sbaglio. Quando uno dei due era ancora in pista, il distacco non veniva scritto e valeva zero: *Al fotofinish* e *Mannaggia* scattavano con qualunque distacco, e *Un'altra categoria* (un minuto di vantaggio) non poteva scattare mai. Ora, se l'altro non è ancora arrivato, vale l'ultimo distacco misurato, e una sfida è persa solo quando si taglia il traguardo.

## Limiti

- Nessuno ha ancora giocato un campionato intero a mano: le stagioni sono state provate dal pilota automatico e dal banco. I livelli di difficoltà sono una stima.
- Accanto si vede un solo avversario; gli altri cinque si sentono solo nella posizione e nell'ordine d'arrivo.

## Gli otto campionati sulle piste nostre

Gli undici campionati qui sopra usano le piste del 1990, che col gioco non vengono. Per chi non le ha ce ne sono altri otto, sulle sedici piste di `data/piste`. Il banco li ha corsi tutti: nessun avversario si è ritirato, e Skid Vicious li vince tutti.

| Campionato | Livello | Tappe | |
|---|---|---|---|
| Primi Chilometri | 1 | 4 | per capire come funziona |
| Coppa della Riviera | 2 | 5 | cinque granturismo, a ognuno la sua |
| Fuori dall'Asfalto | 3 | 5 | le tre integrali fra terra, ghiaccio, neve e sabbia |
| I Nottambuli | 3 | 6 | sempre al buio |
| Il Gran Baraccone | 4 | 6 | le piste acrobatiche; correre puliti vale quattro punti |
| Otto Volanti | 4 | 8 | un'auto diversa a ogni tappa, tempo a sorpresa |
| Fine Corsa | 5 | 6 | prototipi e monoposto, senza assetto |
| Il Giro Completo | 6 | 16 | tutte |

La difficoltà per chi gioca è stimata, non provata.
