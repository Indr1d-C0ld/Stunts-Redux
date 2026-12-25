# Gamepad e piste: codici, formati, fonti

Tutti i formati sono aperti: testo in UTF-8, oppure il TRK del 1990. Sono pensati per essere scritti anche a mano e scambiati.

## Gamepad

### Trust GXT 542 Muta

| | |
|---|---|
| Via cavo, su Linux | si presenta come `shanwan Android GamePad`, 2563:0526; senza vibrazione |
| Via Bluetooth | si presenta come `Xbox Wireless Controller`, 045e:02e0; la vibrazione funziona |
| Ricevitore a 2,4 GHz | codice non documentato: si sceglie il profilo a mano una volta e il gioco se lo ricorda |
| Disposizione | croce in alto a sinistra, levette basse e simmetriche, lettere come sull'Xbox, grilletti analogici |

Tre cose non sono verificate con il gamepad in mano: il codice del ricevitore, la mappa dei tasti via cavo (ricavata dalla fonte) e la misura vera di zone morte e fondo corsa. I numeri del profilo sono un punto di partenza; la taratura guidata li sostituisce con quelli misurati.

Il codice 045e:02e0 è anche quello di alcuni Xbox One S via Bluetooth. Qui vince il Muta; chi ha l'altro sceglie *Xbox One* una volta sola.

### Profili

Un file per gamepad in `data/gamepad`; quelli modificati vanno in `gamepad/` nella cartella dati di chi gioca (su Linux `~/.local/share/melchior/stunts/`). Righe principali:

| Riga | |
|---|---|
| `nome`, `famiglia`, `note` | come si chiama, quale disegno e quali lettere usare, avvertenze |
| `riconosce 2563:0526` oppure `riconosce muta` | codice USB, o un pezzo del nome |
| `mappa …` | mappa di SDL, per i gamepad che SDL non conosce |
| `schema classico` | classico, arcade, levette, mancino |
| `lega gas rt sud` | cambia i tasti di un'azione: uno o due |
| `sterzo 0.10 0.97 0.60` | zona morta, fondo corsa, curva; lo stesso per `gas` e `freno` |
| `prontezza 9` | corse complete del volante al secondo; 0 è immediato |
| `vibra 0.8 0.5 0.8 0.7 1` | forza totale, motore, fondo, gomme, urti |

Una riga sbagliata si salta: il resto del profilo vale.

## Piste

### TRK

1802 byte, lo stesso formato di Stunts: 900 byte di elementi, uno di scenario, 900 di terreno, uno finale. Gli elementi grandi occupano la cella a nord-ovest; le altre celle portano i segnaposto FF, FE e FD. Le righe del terreno sono scritte nell'ordine opposto a quelle degli elementi. Le 41 piste, lette e riscritte, tornano identiche byte per byte.

Accanto a `NOME.TRK` può stare `NOME.txt` con titolo, autore, note e tempo dell'autore. L'originale lo ignora.

### `.pista` e codice

Il file `.pista` è un testo con titolo, autore, note e il codice della pista. Il codice comincia con `STUNTS1.` e continua in base64 per indirizzi: scenario, titolo, autore, celle e terreno compressi con un codificatore aritmetico adattivo, somma di controllo. La più ricca delle piste originali sta in meno di 1500 caratteri. Gli a capo aggiunti dai programmi di posta e il testo attorno non danno fastidio; un codice rovinato viene rifiutato.

### Stampi

Ritagli riutilizzabili, in `data/stampi` e in `stampi/` nella cartella dati:

```
stampo Parabolica a destra
misure 4 4
pezzo 04 0 0
pezzo 28 0 1
```

`pezzo` porta il codice esadecimale dell'elemento e la sua cella, contando da ovest e da sud.

## Fonti

- Muta sotto Linux: [sthu.org](https://www.sthu.org/misc/trust-gxt-452.html).
- Muta, disposizione e funzioni: [smartworld.it](https://www.smartworld.it/recensioni/trust-muta-gxt-542), [manuale](https://manuals.plus/trust/gxt-542-muta-wireless-gaming-controller-manual.pdf), [scheda tecnica](https://www.bluechip.de/media/pdf/5b/e5/f2/Datenblatt_104283.pdf).
- Editor del 1990: [Stunts Wiki, In-game editor](https://wiki.stunts.hu/wiki/In-game_editor), [MobyGames](https://www.mobygames.com/game/329/stunts/).
- Un editor moderno fatto dagli appassionati: [Stunts Wiki, Bliss](https://wiki.stunts.hu/wiki/Bliss).
- Formato TRK: `analisi/` e la lettura delle piste originali.
