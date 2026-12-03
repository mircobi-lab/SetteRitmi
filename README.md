# MBStudio91 SetteRitmi

Batteria elettronica in stile MBStudio91 per Mac, Windows e Linux (VST3, AU su Mac, app autonoma). Ha sette macchine da scegliere con un tasto: 505, 606, 626, 707, 727, 808 e 909.

Tutto il kit è accordato due semitoni sotto, tranne charleston, piatti, campanaccio, agogo, campanelle e tamburello, che restano alla loro altezza. La manopola INTONAZIONE parte da lì e sposta di ±12 semitoni.

Nessun suono viene da campioni di altri. Ogni strumento è una ricetta scritta da zero: un corpo con la caduta d'intonazione, i modi della pelle, del legno o della campana, il battente e la cordiera. I piatti hanno dodici parziali inarmoniche su due bande e un inviluppo a due tempi, il battimani è fatto di raffiche di rumore. Per le macchine che in origine usavano campioni, il suono passa poi da un convertitore a pochi bit e a bassa frequenza, che gli dà la stessa grana.

## Scaricare

Le versioni compilate le prepara GitHub a ogni aggiornamento, nella pagina [Releases](../../releases/latest).

| File | Cosa contiene |
|---|---|
| SetteRitmi-VST3-mac.zip | plugin VST3 per Mac (Apple Silicon e Intel) |
| SetteRitmi-AU-mac.zip | plugin Audio Unit per Mac |
| SetteRitmi-App-mac.zip | versione autonoma per Mac |
| SetteRitmi-VST3-win.zip | plugin VST3 per Windows 64 bit |
| SetteRitmi-App-win.zip | versione autonoma per Windows |
| SetteRitmi-VST3-linux.zip / SetteRitmi-App-linux.zip | Linux 64 bit |

Su Mac il plugin non è firmato da Apple. Dopo averlo copiato, nel Terminale:

```
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/SetteRitmi.vst3 ~/Library/Audio/Plug-Ins/Components/SetteRitmi.component /Applications/SetteRitmi.app
```

## Le macchine

| Tasto | Strumenti | Carattere |
|---|---|---|
| 505 | 16: batteria, conga e timbales | 8 bit a 25 kHz, banda stretta |
| 606 | 7: cassa, rullante, due tom, charleston, piatto | analogica |
| 626 | 16: batteria, tamburello, seconda cassa e secondo rullante, agogo | 8 bit compressi a 25 kHz |
| 707 | 15: batteria, campanaccio, tamburello, seconda cassa e secondo rullante | 8 bit a 25 kHz, piatti a 6 bit |
| 727 | 15: bongo, conga, timbales, agogo, cabasa, maracas, fischietti, quijada, campanelle | 8 bit a 25 kHz, ultimi due a 6 bit |
| 808 | 16: batteria, maracas, campanaccio, claves, tre conga | analogica |
| 909 | 11: batteria analogica, charleston, crash e ride | piatti a 6 bit |

I pad seguono lo stesso ordine su tutte le macchine dove possibile (1 cassa, 2 rullante, 3-5 tom, 6 rim, 7 battimani, 8-9 charleston, 10 piatto, 11 ride, 12 campanaccio). Così un pattern scritto su una macchina suona sensato anche sulle altre. La 727 fa eccezione, perché ha solo percussioni latine. I pad che una macchina non ha restano spenti.

## Il pannello

- **MACCHINA**: i sette tasti in alto.
- **PAD**: 16 pad in gomma, con il pad 1 in basso a sinistra. Un clic suona il pad e lo sceglie: più in alto si clicca, più forte suona.
- **SCHERMO**: macchina e tipo di suono, pattern, passi e scala, swing, tempo, il pad scelto e la griglia di tutto il pattern con il passo che suona.
- **STRUMENTO**: livello, intonazione (±12 semitoni), decadimento, tono e pan del pad scelto. Sulle macchine a campioni l'intonazione cambia anche la durata, come quando si accelera un campione.
- **MASTER**: tempo, swing (50-75%), accento, saturazione, volume.
- **SEQUENCER**: 16 pattern da 16 passi, con lunghezza da 1 a 16 passi e scala 1/16, 1/16T, 1/8T o 1/32. ACCENTO fa scrivere sulla riga degli accenti. Ci sono anche CANCELLA RIGA, CANCELLA TUTTO e COPIA AVANTI, che copia il pattern nel successivo e ci si sposta.
- **PLAY**: con il DAW in riproduzione il sequencer segue il DAW; con il DAW fermo o nell'app autonoma va col tempo interno.
- **REC**: mentre suona, i colpi dai pad e dal MIDI vengono scritti sul passo più vicino.
- **ESPORTA KIT**: salva tutti i pad della macchina scelta in WAV a 48 kHz e 24 bit, a -1 dBFS, con le regolazioni del momento. Vanno in `Documenti/MBStudio91/SetteRitmi/Kit`.
- **CARICA KIT**: carica una cartella di suoni tuoi (WAV, AIFF, FLAC, MP3 oppure OGG, fino a 20 secondi l'uno). Un file il cui nome comincia con un numero da 1 a 16 va in quel pad, come "01 BD cassa.wav"; gli altri file riempiono i pad liberi in ordine alfabetico. La cartella si può anche trascinare sul pannello. Un singolo file si carica trascinandolo su un pad oppure col tasto destro sul pad. Un pad con un suono caricato ha il LED ambra e il nome del file in ambra. Livello, intonazione, decadimento (da metà in giù accorcia), tono e pan funzionano anche sui suoni caricati. Questi suoni non seguono l'accordatura del kit e restano anche cambiando macchina.
- **KIT INTERNO**: rimette in tutti i pad i suoni della macchina; un pad solo si rimette col tasto destro.
- Il progetto del DAW ricorda i file caricati e li ricarica alla riapertura, se sono ancora nella stessa cartella. ESPORTA KIT salva anche i suoni caricati, così un kit esportato si ricarica uguale.
- **MIDI**: mappa General MIDI (36 cassa, 38 rullante, 42 charleston chiuso...) oppure cromatica, con il pad 1 sulla nota 36.
- **PANIC**: spegne subito tutti i suoni.

I 10 pattern di partenza sono ritmi di base scritti per questo strumento. Il pattern 8 è pensato per la 727.

## Fonti

I dati sono stati controllati il 3 dicembre 2026.

- 909: 11 strumenti; i piatti (charleston, crash e ride) sono campioni a 6 bit, il resto è analogico. Fonte: [Wikipedia](https://en.wikipedia.org/wiki/Roland_TR-909).
- 707 e 727: tutti i suoni sono campioni a 25 kHz e 8 bit, alcuni a 6 bit. Fonte: [comunicato Roland del 2021](https://www.roland.com/us/company/press_releases/2021/Roland-Announces-TR-707-and-TR-727-Software-Rhythm/). I suoni a 6 bit sono i due piatti della 707 e la quijada e le campanelle della 727. Fonte: [HKA Design](https://hkadesign.org.uk/tr707cymbals.html).
- 505: campioni a 8 bit a 25 kHz, 16 suoni. Fonte: [Wikipedia](https://en.wikipedia.org/wiki/Roland_TR-505).
- 626: le fonti non concordano. Secondo [Red Bull Music Academy](https://daily.redbullmusicacademy.com/2014/11/roland-by-the-numbers) sono campioni a 12 bit, secondo [Polynominal](https://www.polynominal.com/roland-tr626/) sono 8 bit compressi a 25 kHz. Qui è stata seguita la seconda.

Roland e TR sono marchi di Roland Corporation. SetteRitmi non è collegato a Roland e non contiene suoni, campioni o codice Roland.

## Compilare in locale

Serve CMake 3.22 o successivo; JUCE 9.0.5 viene scaricato da solo.

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target SetteRitmi_VST3 SetteRitmi_Standalone
```

`setteritmi_render` prova il motore senza JUCE. Scrive in WAV tutti i pad di ogni macchina e due battute di pattern, e stampa picco e livello di ogni suono.

L'icona delle app la genera `Assets/brand/make_icon.py` (Python con Pillow).

## Licenza

GPL v3. Font del kit MBStudioUI con le rispettive licenze libere nella cartella `MBStudioUI`.
