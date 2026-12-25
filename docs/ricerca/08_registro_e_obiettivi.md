# Registro, statistiche e obiettivi

Fatto il 24/12/2026. Il codice: `engine/nucleo/{cronista,obiettivi}`, `engine/grafica/icone`, `engine/app/gioco_{registro,annunci,schermo_registro}`. I dati: `data/obiettivi`, `data/icone`.

## Il cronista

Guarda la corsa passo per passo, 480 volte al secondo, e non la tocca: la fisica non sa che c'è, quindi replay e tempi restano identici. Costa circa un microsecondo per passo. Alla fine compila il **referto**: un centinaio di misure con il loro nome, scritte come testo su una riga.

Ogni 10 metri di strada prende anche un campione di **telemetria**: tempo, velocità, giri, marcia, gas, freno, sterzo, accelerazioni, quota. Contare i metri e non i secondi permette di confrontare due corse nello stesso punto della pista.

Un elemento (giro della morte, avvitamento, tubo, tornante) conta solo se ci si è entrati da soli e se ne è usciti dall'altra parte. Dopo una rimessa in pista si ricomincia dall'elemento dopo.

## Che cosa entra nel registro

| Entra | Non entra |
|---|---|
| ogni corsa guidata, finita o lasciata, dopo 50 metri | la dimostrazione |
| i duelli, quando si sa chi ha vinto | la prova di una pista dal cantiere |
| | il seguito guidato riprendendo da un replay |

Le corse con un'auto o un avversario cambiati da una mod restano nell'elenco, ma hanno conti separati (`corse_mod`, `km_mod/auto:SIGLA`...) e non fanno raggiungere le imprese del gioco: un'auto da 900 km/h le regalerebbe tutte.

I file, nella cartella del giocatore, sotto `registro/`:

| | |
|---|---|
| `corse.txt` | una riga per corsa, si aggiunge soltanto |
| `contatori.txt` | la carriera. Se manca si rifà da `corse.txt`, tranne ciò che succede fuori dalle corse (piste salvate, fotografie, replay guardati) |
| `obiettivi.txt` | quali, quando, su che pista, con che auto |
| `telemetria/` | un CSV per corsa, le ultime 300; in `primati/` quello di ogni primato, che non si butta |

Una riga rovinata si salta e il gioco lo dice; le altre restano. La prima volta che si apre il gioco con il registro, i primati e le sfide già fatti contano, senza notizie a cascata.

## Gli obiettivi

610: 129 serie da quattro gradi (bronzo, argento, oro, platino) e 94 imprese singole. Dodici categorie, ognuna con forma, trama e smalto suoi. Ogni auto e ogni avversario hanno una serie loro.

Si raggiungono nel momento in cui succede la cosa, non al traguardo: quattro volte al secondo si guardano i conti della carriera più quelli della corsa in corso, 71 microsecondi a volta. La notizia compare a sinistra per cinque secondi, meno se ce ne sono altre in coda, con una fanfara che cambia col metallo.

**Le soglie** sono state scelte guardando che cosa succede davvero: `banco cronaca AUTO [PILOTA]` corre le 41 piste con qualche errore apposta e stampa minimo, metà e massimo di ogni misura. Tre erano sbagliate e sono state corrette: tre gomme a terra insieme non capitavano mai (ora due), la meccanica sotto il 45% nemmeno (ora 80%), venticinque pezzi rotti capitavano una volta su due (ora sessanta). Le soglie alte delle serie, invece, sono una scelta: nessuno le ha ancora raggiunte giocando.

## Le icone

Non sono immagini ma piccole scene: `valigia ; stella 8 -6 *0.4`. Il gioco le disegna quando servono, in 5 millisecondi, con la luce dall'alto a sinistra, il contorno e le nove rampe di colore uguali in ogni scenario. Le stesse righe valgono a 48 e a 96 pixel. Quelle da raggiungere sono in grigio e si colorano dal basso man mano che ci si avvicina.

Da dove vengono i circa 400 oggetti: poco meno di metà (`data/icone/comuni.txt`) da *Aether*, l'altro nostro gioco, tradotti dal suo linguaggio; gli altri (`guida.txt`) sono disegnati per questo. Le auto sono le nostre carrozzerie vere, fotografate da `engine/strumenti/sagome`; i volti sono i ritratti dei sei piloti. Niente viene dall'originale del 1990.

Una prova automatica controlla che siano tutte diverse e che ogni oggetto nominato esista.

## Che cosa non è verificato

- Le fanfare sono state misurate (livello, durata, niente saturazione) ma mai ascoltate.
- I comandi col gamepad passano dalle prove, non dal Muta in mano.
- Gli obiettivi legati a una data (Natale, venerdì 17) sono provati solo nella regola.
