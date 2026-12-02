# MBStudio91 JediOtto

Synth digitale in stile MBStudio91 per Mac, Windows e Linux (VST3, AU su Mac, app autonoma), costruito sulla struttura del Roland JD-800 del 1991.

Ogni patch ha 4 tones (A, B, C, D) che suonano insieme. Ogni tone ha la sua onda, un filtro, un amplificatore, tre inviluppi e due LFO. Gli effetti, in comune, sono divisi in due gruppi come sull'originale. Il motore, le 46 forme d'onda, i suoni e il pannello sono scritti da zero: in JediOtto non c'è nessun campione, codice o grafica Roland.

## Scaricare

Le versioni compilate le prepara GitHub a ogni aggiornamento, nella pagina [Releases](../../releases/latest).

| File | Cosa contiene |
|---|---|
| JediOtto-VST3-mac.zip | plugin VST3 per Mac (Apple Silicon e Intel) |
| JediOtto-AU-mac.zip | plugin Audio Unit per Mac |
| JediOtto-App-mac.zip | versione autonoma per Mac |
| JediOtto-VST3-win.zip | plugin VST3 per Windows 64 bit |
| JediOtto-App-win.zip | versione autonoma per Windows |
| JediOtto-VST3-linux.zip / JediOtto-App-linux.zip | Linux 64 bit |

Su Mac il plugin non è firmato da Apple. Dopo averlo copiato, nel Terminale:

```
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/JediOtto.vst3 ~/Library/Audio/Plug-Ins/Components/JediOtto.component /Applications/JediOtto.app
```

## Il pannello

- **TONE**: i tasti LAYER accendono e spengono i 4 tones mentre si suona, i tasti EDIT scelgono quale tone modificare. Sotto ogni tasto LAYER una barra verde mostra quanto suona quel tone.
- **PALETTE**: quattro cursori, uno per tone, sullo stesso parametro (livello, cutoff, risonanza, pan, intonazione fine, attacco, rilascio, profondità d'inviluppo del filtro, vibrato), come i cursori palette dell'originale.
- **WG**: onda, intonazione in semitoni, fine, intonazione casuale a ogni nota, inseguimento della tastiera.
- **PITCH ENV**: inviluppo d'intonazione (profondità, livelli e tempi).
- **TVF**: filtro passa-basso, passa-banda o passa-alto, a 12 o 24 dB, con frequenza, risonanza, inseguimento della tastiera, inviluppo e dinamica; **TVF ENV** a 4 tempi e 3 livelli.
- **TVA**: livello, pan, dinamica; **TVA ENV** a 4 tempi e 3 livelli.
- **LFO 1** e **LFO 2**: TRI, SAW, SQU, S&H, RND, con velocità, ritardo, entrata graduale e sincronia sulla nota; ognuno muove intonazione, filtro e volume.
- **EQ** a tre bande con il medio regolabile.
- **Effetti**: gruppo A con distorsione, phaser, spectrum ed enhancer, gruppo B con chorus, delay ping-pong (anche a tempo con la DAW) e riverbero. L'ordine è fisso.
- **COMUNE**: volume, estensione del pitch bend, aftertouch su vibrato e filtro, 8, 16, 24 o 32 voci.
- **PANIC** spegne subito tutto.

## Le forme d'onda

Sono 46, divise in cinque gruppi:

- ANALOG: SAW, SQUARE, PULSE 25 e 12, TRIANGLE, SINE, SYNC SAW, RESO SAW, SOFT SAW, FAT SQUARE;
- DIGITAL: organi, vocali (AH, OO, EE), campana, vetro, piano elettrico, clavicembalo, ottoni, ance, flauto, archi, basso, HOLLOW, METAL, DIGI 1-4;
- INSIEME: SUPER SAW, STRING ENS, CHOIR ENS, SQUARE ENS, ORGAN ENS, SHIMMER PAD, cioè voci scordate in loop lunghi che si chiudono senza salti;
- ATTACCO: PLUCK (corda pizzicata), MALLET HIT, METAL HIT, KEY CLICK, BREATH ATTACK, BOW NOISE;
- RUMORE: bianco, rosa, aria, rombo.

Le onde periodiche sono calcolate per bande di frequenza, così le note acute non hanno aliasing. Tutte hanno la stessa intensità media.

## Suoni

19 suoni di fabbrica originali, dal PIANO DI CRISTALLO al PAD GALASSIA, e i propri salvabili come file `.jd8` in Documenti/MBStudio91/JediOtto.

## Fonti

Dati controllati il 2 dicembre 2026:

- scheda tecnica ufficiale Roland del JD-800, per polifonia e parti ([support.roland.com](https://support.roland.com/hc/en-us/articles/201938439-JD-800-Technical-Specifications));
- voce Wikipedia sul JD-800, per i 4 tones per patch, i 2 LFO, i filtri, gli effetti e la palette ([en.wikipedia.org](https://en.wikipedia.org/wiki/Roland_JD-800)).

Roland e JD-800 sono marchi di Roland Corporation. JediOtto non è collegato a Roland.

## Compilare in locale

Serve CMake 3.22 o successivo; JUCE 9.0.5 viene scaricato da solo.

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target JediOtto_VST3 JediOtto_Standalone
```

`jediotto_render` prova il motore senza JUCE: suona ogni onda, misura l'intonazione e il consumo con 4 tones e tutti gli effetti.

L'icona delle app la genera `Assets/brand/make_icon.py` (Python con Pillow).

## Licenza

GPL v3. Font del kit MBStudioUI con le rispettive licenze libere nella cartella `MBStudioUI`.

## Le onde originali del JD-800 (solo per uso personale)

Chi ha le ROM d'onda del proprio JD-800 può farle leggere a JediOtto. Le tre ROM d'onda (da 1 MB ciascuna) vanno copiate nella cartella:

- Mac: `~/Documents/MBStudio91/JediOtto/ROM`
- Windows: `Documenti\MBStudio91\JediOtto\ROM`
- Linux: `~/Documents/MBStudio91/JediOtto/ROM`

Il nome dei file non conta: JediOtto le riconosce dal contenuto. All'avvio le sbroglia, ne legge le tabelle (nome, divisioni di tastiera, inizio, loop, nota di ogni campione) e decodifica i campioni. Nel menu WAVE compaiono 108 onde in più, da `JD 001 Syn Saw 1` a `JD 108 Wind Chime`, nell'ordine ufficiale. Il display dice quante onde ha trovato.

Le ROM non fanno parte di questo progetto e non vanno pubblicate. Il formato è stato reimplementato da zero a partire da descrizioni pubbliche; i nomi e la numerazione delle onde vengono dal manuale Roland della JD-800 Model Expansion ([PDF](https://static.roland.com/assets/media/pdf/JUPITER-X_Xm_JD-800_eng01_W.pdf)). L'intonazione di ogni campione è ricavata dai campi della tabella e controllata con `jediotto_rom_test`: 68 onde intonate su 71 misurabili stanno entro 40 cent; le altre sono suoni non armonici o a quinta (per esempio EML 5th).

Se in un progetto c'è un'onda della ROM e le ROM poi non ci sono, quel tone usa l'ultima onda disponibile.
