# VCA1 Guitar, VCA1 Bass og VCA1 Drums

Tre VST3-kompressorer i dbx 160-stil, bygget fra én felles kodebase. Hver plugin har sin egen fargedrakt og tre VOICE-innstillinger laget for sitt instrument.

| Plugin | Farger | VOICE |
|---|---|---|
| VCA1 Guitar | dieselblå | CLEAN, RHYTHM, LEAD |
| VCA1 Bass | mørk blå og oransje | FINGER, PICK, SLAP |
| VCA1 Drums | mørk blå og vinrød | PUNCH, ROOM, SMASH |

## Panelet (fra venstre)

- **VU-meter** med varmt gult lys. Viser INPUT, OUTPUT eller GAIN REDUCTION (knappene IN / OUT / GR). 0 VU = -18 dBFS.
- **Terskel-LED-er**: grønn BELOW (under terskel), gul OVER EASY (i den myke knekken), rød ABOVE (komprimerer).
- **THRESHOLD** (-50 til 0 dB): hvor kompresjonen starter.
- **COMPRESSION** (1:1 til ∞:1): ratio. Helt til høyre er det limiter.
- **OUTPUT GAIN** (-20 til +20 dB): make-up gain.
- **VOICE**: tre ferdige innstillinger for instrumentet. Et trykk flytter knappene til et godt startpunkt, og setter i tillegg den indre karakteren (se under). Knappene kan justeres fritt etterpå.
- **OVER EASY**: myk knekk rundt terskelen (10 dB bred).
- **BYPASS**: lyser rødt når kompressoren er forbigått.

Alle knapper er svarte med kromkant. Vinduet kan skaleres i hjørnet.

## Hva VOICE gjør

En VOICE setter fire indre ting som ikke har egne knapper:

- høypass i sidekjeden (bassen får ikke kompressoren til å pumpe),
- hvor raskt den reagerer (tregere angrep slipper gjennom mer anslag),
- hvor mye VCA-farge (svak harmonisk metning når den jobber hardt),
- parallellmiks (SMASH på trommer er ca. halvt komprimert, halvt tørt).

| Plugin | VOICE | Startpunkt | Karakter |
|---|---|---|---|
| Guitar | CLEAN | -27 dB, 3:1, Over Easy, +4.5 dB | jevne, glassklare cleans |
| Guitar | RHYTHM | -23 dB, 2.5:1, Over Easy, +2 dB | tregt angrep, limer akkorder |
| Guitar | LEAD | -30 dB, 6:1, hard, +8 dB | raskt og fast, lang sustain |
| Bass | FINGER | -22 dB, 4:1, Over Easy, +4 dB | rund og jevn |
| Bass | PICK | -24 dB, 5:1, hard, +5 dB | temmer plekter-anslaget |
| Bass | SLAP | -26 dB, 8:1, hard, +7.5 dB | raskt og fast på slap og pop |
| Drums | PUNCH | -24 dB, 4:1, hard, +5.5 dB | tregt angrep, kick og skarp |
| Drums | ROOM | -28 dB, 3:1, Over Easy, +4 dB | overheads og rom, cymbaler pumper ikke |
| Drums | SMASH | -34 dB, 10:1, hard, +6 dB | parallell knusing for trommebuss |

VOICE-ene finnes også som programliste i Cubase.

## Slik fungerer kompressoren

- Feed-forward, ekte RMS-detektor i log-domenet, linket stereo.
- Programavhengig angrep og slipp, som på dbx 160: ca. 15 ms ved 10 dB over terskel, 5 ms ved 20 dB, 3 ms ved 30 dB. Slipp med 120 dB per sekund.
- Kort hold før slippet (12 ms gitar, 26 ms bass, 20 ms trommer), så dype toner ikke får gain-reduksjonen til å dirre og forvrenge.
- Ingen latency.

## Bygge på Windows med GitHub Actions

1. Last opp hele mappen til et GitHub-repo (husk mappen `.github/workflows`).
2. Gå til **Actions**. Bygget starter av seg selv ved hver opplasting.
3. Når den er grønn, last ned **VCA1-Windows** nederst på siden.
4. Pakk ut. Kopier de tre `.vst3`-mappene fra `VST3` til `C:\Program Files\Common Files\VST3`.
5. I Cubase: Studio > VST Plug-in Manager > Rescan. Pluginene ligger under produsenten **Homebrew**.

Mappen `Standalone` har frittstående .exe-versjoner for rask testing uten Cubase.

## Endre ting selv

Farger, navn og VOICE-verdier står samlet i `Source/Variant.h`.
