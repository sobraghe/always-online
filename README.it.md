# Always Online

[![Download](https://img.shields.io/github/downloads/sobraghe/always-online/total?label=download&color=0ab9e6)](https://github.com/sobraghe/always-online/releases/latest)

*[Read in English](README.md)*

Un piccolo modulo per Nintendo Switch modificate che annulla la modalità aereo, così la console resta raggiungibile. Comprende un overlay facoltativo per Ultrahand, **BT Switch**, che spegne solo il Bluetooth.

## Perché esiste

È pensato per le console con un **controllo parentale da remoto**, dove il genitore imposta o ferma il tempo di gioco dal telefono o dal computer. L'ho sviluppato per affiancare [PlayGuard](https://github.com/boreale-labs/PlayGuard) di [JigSawFr](https://github.com/JigSawFr), con il suo accesso remoto (agente Boréale).

Quei controlli funzionano solo se la console è in rete. Un bambino può attivare la modalità aereo e mettere apposta la console offline, così i comandi del genitore non arrivano più. Always Online serve a evitarlo: entro circa 10 secondi la modalità aereo viene annullata e la console torna raggiungibile.

![Esempio di pannello per il controllo da remoto: tempo di oggi, storico e limiti per giorno](docs/panel-example-it.png)

*Esempio: il mio pannello web personale, che comanda PlayGuard da remoto attraverso un broker MQTT (flespi). Da sinistra: tempo di oggi, storico, limiti per giorno. Dati dimostrativi. Il pannello non è compreso in questo progetto.*

Da solo non è un controllo parentale: non mette limiti di tempo e non blocca i giochi. Mantiene solo il collegamento per lo strumento che lo fa. Non può fare nulla se il router è spento, se la rete Wi-Fi salvata viene cancellata o se qualcuno toglie il modulo dalla SD.

Per la rete salvata aiuta il controllo parentale di Nintendo: quando è attivo, [per modificare o cancellare le impostazioni Internet serve sempre il PIN](https://www.nintendo.com/my/support/switch/parentalcontrols/app/index.html). Per aggiungere una rete nuova invece no.

### Perché c'è BT Switch

Il più delle volte la modalità aereo è la scappatoia di un bambino dal controllo parentale. Può però succedere anche senza volerlo: un fratellino accende un altro controller e si intromette nella partita. La modalità aereo scollega quel controller, ma spegne anche il Wi-Fi, e con lui il controllo da remoto.

BT Switch spegne solo il Bluetooth: chi gioca non viene disturbato e la console resta raggiungibile.

| Installer, tema scuro | Installer, tema chiaro |
|---|---|
| ![Installer con il tema scuro](docs/installer-it.png) | ![Installer con il tema chiaro](docs/installer-light-it.png) |

| Aspetto | Pagina di BT Switch | Overlay BT Switch |
|---|---|---|
| ![Scelta di tema e colore](docs/appearance-it.png) | ![Pagina di BT Switch](docs/bt-switch-page-it.png) | ![Overlay](docs/overlay-it.png) |

## Cosa fa

**Always Online**
- Ogni 10 secondi controlla se la modalità aereo è attiva. Se lo è, riaccende Wi-Fi, Bluetooth e NFC, con le loro impostazioni salvate.
- Se è spento solo il Bluetooth, non lo tocca.
- Non sceglie e non cambia le reti Wi-Fi. Se non c'è una rete conosciuta, la console resta scollegata.

**BT Switch** (facoltativo)
- Un overlay che spegne e riaccende il Bluetooth senza toccare il Wi-Fi. Serve a evitare che si colleghino controller indesiderati.
- Col Bluetooth spento si scollegano *tutti* i controller e le cuffie senza fili. Per riaccenderlo usa i Joy-Con agganciati, i comandi della Switch Lite o lo schermo touch.

Le due parti sono indipendenti: puoi installarne una sola o tutte e due.

## Cosa serve

- Nintendo Switch con [Atmosphère](https://github.com/Atmosphere-NX/Atmosphere)
- Un launcher di homebrew, per aprire l'installer
- Solo per BT Switch: nx-ovlloader e Ultrahand (o Tesla Menu)

## Installazione

1. Scarica `Always-Online.nro` dalla pagina **Releases** e copialo nella cartella `switch` della SD.
2. Aprilo e scegli **Installa**, poi riavvia la console.
3. Facoltativo: scegli **BT Switch**, poi **Installa**. Non serve riavviare.

Preferisci farlo a mano? Estrai `Always-Online-manual.zip` nella radice della SD e riavvia. Per l'overlay, copia `bt-switch.ovl` in `switch/.overlays`.

L'installer è in italiano, inglese, francese, tedesco, spagnolo, portoghese e olandese. Per cambiarla tocca il pulsante della lingua o premi **-**.

## Uso

Tocca i pulsanti sullo schermo, oppure spostati con le frecce e premi **A**. La lettera nell'angolo di un pulsante è la sua scorciatoia.

| Voglio | Come |
|---|---|
| Spegnere solo il Bluetooth | Ultrahand > BT Switch > **A** su "Bluetooth" |
| Mettere in pausa Always Online, **per esempio in aereo** | Apri l'installer, scegli **Pausa** (L), poi inserisci il PIN del controllo parentale. Per riprendere scegli **Riprendi** (L) |
| Vedere cosa sta facendo | Leggi `config/always-online/status.txt` |
| Cercare aggiornamenti | Apri l'installer e scegli **Aggiornamenti** (ZR). Lì attiva **Ricevi anche le beta** (Y) se vuoi provarle. Dalla 0.10.0 l'installer ti avvisa anche all'apertura se c'è una versione nuova, e scegli tu: subito o più tardi |
| Cambiare tema o colore | Apri l'installer e scegli **Aspetto** (ZL). All'inizio segue il tema della console |
| Disinstallare | Apri l'installer e scegli **Disinstalla** (X), poi riavvia |

> **In aereo:** metti in pausa o disinstalla Always Online prima del volo. Altrimenti la modalità aereo non resta attiva.

### Protezione con PIN

Se la console ha un PIN del controllo parentale, l'installer chiede se richiederlo per disinstallare Always Online. La scelta è tua.

Per mettere in pausa il PIN è sempre richiesto, così un bambino non può farlo da solo. Se la console non ha un PIN, può farlo chiunque. Per riprendere non serve.

Il PIN vale solo per l'installer: chi può accedere ai file della SD può comunque togliere il modulo o metterlo in pausa, creando il file vuoto `config/always-online/pause.txt`. BT Switch non chiede mai il PIN.

## Se la console non si avvia

Spegnila, metti la SD in un computer e cancella la cartella `atmosphere/contents/4200000000A1F0FF`.

## Come funziona

Il modulo ha uno stack di 16 KB, non usa memoria dinamica e dorme fra un controllo e l'altro. Chiede a `nifm` se la comunicazione senza fili è attiva e, se serve, la riaccende; `set:sys` ripristina le impostazioni salvate e `btm:sys` riaccende la radio Bluetooth.

Quando BT Switch spegne il Bluetooth lascia un file, `config/bt-switch/bluetooth_off.txt`. Finché esiste, Always Online ripristina il Wi-Fi ma non il Bluetooth. Se il Bluetooth risulta di nuovo acceso, il modulo cancella quel file.

Scrive solo file sulla SD e cambia solo quelle impostazioni senza fili. Il modulo non si collega a nessun server. L'installer si collega a GitHub solo per cercare versioni nuove, nella pagina Aggiornamenti e, dalla 0.10.0, anche all'apertura: legge `updates.txt` da questo repository e, se scegli di aggiornare, scarica il file nuovo e ne controlla dimensione e SHA-256 prima di sostituirsi. Niente raccoglie dati.

## Compilazione

Servono devkitPro (devkitA64, libnx, switch-tools), clang con lld, Python 3 e zip.

```sh
./build.sh
```

I file finiscono in `build/`. Quelli della Release sono stati compilati con strumenti costruiti dai sorgenti ufficiali di newlib, libnx e switch-tools. **Le impostazioni predefinite di `build.sh` per devkitPro non sono ancora state provate**: segnalazioni benvenute. I commenti nel codice sono in italiano.

## Avvertenza

Si usa a proprio rischio. Il progetto non è affiliato a Nintendo né agli autori di Atmosphère, Ultrahand o degli altri strumenti citati.

## Grazie a PlayGuard

Questo progetto esiste grazie a **[PlayGuard](https://github.com/boreale-labs/PlayGuard)**, l'app di controllo parentale per Nintendo Switch modificate creata da [JigSawFr](https://github.com/JigSawFr) come parte di [Boréale](https://boreale.dev/). Limiti di tempo, PIN e accesso remoto sono opera sua: Always Online aiuta solo la console a restare raggiungibile. Se ti serve un controllo parentale, parti da lì.

L'accesso remoto usa [boreale-link](https://github.com/boreale-labs/boreale-link), dello stesso autore. Entrambi sono GPLv3.

Always Online è un progetto indipendente: non contiene codice di PlayGuard e non è realizzato né approvato dal suo autore. Segnala qui i problemi di Always Online, non a PlayGuard.

## Licenza e crediti

[GPLv2](LICENSE). Di sobraghe.

- [libtesla](https://github.com/WerWolv/libtesla) di WerWolv (GPLv2), inclusa in `bt-switch/libtesla`
- [stb_truetype](https://github.com/nothings/stb) di Sean Barrett (pubblico dominio / MIT)
- [libnx](https://github.com/switchbrew/libnx) di switchbrew e collaboratori (ISC)
