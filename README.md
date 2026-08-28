# Kaplicka

Autonomní ovladač zvonu na kapličce pro **Waveshare RP2350-Relay-6CH-W** s USB zvukovkou pro Raspberry Pi Zero.

Firmware v C rozhoupává zvon vačkou na 12V motoru (přes autorelé a cyklovač stěrače), přehrává liturgické vzory zvonění a (po zapojení I2S mikrofonu) streamuje zvuk do Pi Zero jako USB audio zařízení. Konfigurace a synchronizace času probíhá přes USB CDC serial.

[![Build](https://github.com/fedurca/kaplicka/actions/workflows/build.yml/badge.svg)](https://github.com/fedurca/kaplicka/actions/workflows/build.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![SemVer](https://img.shields.io/badge/semver-0.1.6-green.svg)](https://semver.org)

## Cíl projektu

Jeden firmware pro **Waveshare RP2350-Relay-6CH-W**, který:

1. **Zvoní autonomně** podle rozvrhu uloženého ve flash paměti
2. **Přijímá konfiguraci a čas** z Raspberry Pi Zero přes **USB CDC serial**
3. **Streamuje zvuk zvonu** do Pi Zero jako **USB UAC2 mikrofon** (1 kanál, 16 kHz) — po zapojení I2S
4. **Spouští zvonění** sekvencí pulzů relé → externí 30A autorelé → cyklovač stěrače → vačka rozhoupává zvon
5. **Notifikuje Pi Zero** start/konec sekvence přes CDC → Pi nahraje celou sekvenci jako WAV pro vyhodnocení a kalibraci
6. **Přehrává definované vzory zvonění** s kalibrovatelným wind-up a intervalem mezi údery

Vychází z [het68](https://github.com/fedurca/het68) (USB I2S zvukovka), rozšířeného o relé, scheduler, pattern player a flash konfiguraci.

## Architektura

```mermaid
sequenceDiagram
  participant Sched as Scheduler
  participant Player as PatternPlayer
  participant CDC as USB CDC
  participant Relay as Rele
  participant Bell as Zvon
  participant Daemon as bell_recorder.py

  Sched->>Player: pattern_player_start POLEDNE
  Player->>CDC: EVENT SEQUENCE_START duration_ms
  CDC->>Daemon: spustit arecord
  loop wind_up_count
    Player->>Relay: pulz vačky
  end
  loop 12 uderu
    Player->>Relay: pulz vačky
    Player->>CDC: EVENT STRIKE n
    Relay->>Bell: rozhoupání
    Player->>Player: cekat strike_interval_ms
  end
  Player->>CDC: EVENT SEQUENCE_DONE
  Daemon->>Daemon: ulozit WAV + JSON
```

```mermaid
flowchart LR
  subgraph piZero [Raspberry Pi Zero]
    NTP[NTP cas]
    ConfigTool[sync_config.py]
    Daemon[bell_recorder.py]
    Eval[calibrate.py]
  end

  subgraph rp2350 [RP2350-Relay-6CH-W]
    CDC[USB CDC]
    UAC[USB UAC2 1ch]
    Flash[(Flash config)]
    Sched[Scheduler]
    Relay[Relay pulse]
    I2S[I2S mic PIO]
  end

  subgraph mechanics [Mechanika]
    AutoRelay[30A autorele]
    CycleCtrl[Cyklovac sterace]
    Motor[12V DC motor]
    Cam[Vacka]
    Bell[Zvon]
  end

  NTP --> ConfigTool
  ConfigTool -->|TIME ADD SAVE| CDC
  CDC --> Flash
  Flash --> Sched
  Sched --> Player
  CDC -->|EVENT SEQUENCE_*| Daemon
  Relay --> AutoRelay --> CycleCtrl --> Motor --> Cam --> Bell
  Bell -->|zvuk| I2S --> UAC --> Daemon
  Daemon -->|WAV| Eval
```

## Mechanika a kalibrace vačky

Vačka zvon **rozhoupává** — první slyšitelný úder nepřichází hned. Před prvním počítaným úderem proběhne **wind-up fáze** (N otáček vačky). Mezi údery firmware čeká kalibrovatelný interval (`strike_interval_ms`, cíl **3000 ms**).

**Řetězec:** REL1 (CH1) → cívka externího 30A autorelé → cyklovač stěrače → 12V DC motor → vačka → zvon

- 1 pulz relé = **1 otáčka vačky** (cyklovač stěrače)
- Firmware **nepřekračuje** cyklovač — každý úder = jeden pulz, mezi pulzy čeká `interval_ms`
- **Relé na desce potřebují externí napájení 7–36 V** na šroubovací svorky; USB samo o sobě cívky nenapájí

### Kalibrovatelné parametry (flash)

| Parametr | Default | Popis |
| -------- | ------- | ----- |
| `wind_up_count` | 3 | Otáčky vačky před prvním počítaným úderem |
| `wind_up_interval_ms` | 800 | Interval mezi wind-up otáčkami |
| `strike_interval_ms` | 3000 | Interval mezi údery (poledne, klekání, úmíráček) |
| `pulse_ms` | 200 | Délka pulzu relé |
| `record_duration_ms` | 45000 | Rezerva pro Pi Zero nahrávání |

### Postup kalibrace (iterativní s Pi Zero)

1. `PLAY TEST` — ověřit reakci cyklovače (4× @ 1 s)
2. `WINDUP <n>` — dokud první úder zazní po správném rozhoupání
3. `INTERVAL <ms>` — podle WAV analýzy (`calibrate.py`) cíl ~3000 ms
4. Ověřit každý vzor nahrávkou celé sekvence

## Vzory zvonění

Každý vzor = **wind-up** + sekvence úderů a pauz. Definice v [`src/patterns.c`](src/patterns.c).

| Vzor | Údery | Interval | Pauzy | Délka (bez wind-up) |
| ---- | ----- | -------- | ----- | ------------------- |
| `POLEDNE` | 12 | 3 s | – | ~33 s |
| `KLEKANI` | 6 | 3 s | – | ~15 s |
| `UMR_MUZ` | 3×3 = 9 | 3 s v trojici | 5 s, 10 s | ~33 s |
| `UMR_ZENA` | 2×3 = 6 | 3 s v trojici | 5 s | ~14 s |
| `TEST` | 4 | 1 s | – | ~3 s |

```
POLEDNE:   [wind-up × N]  ·  ·  ·  ·  ·  ·  ·  ·  ·  ·  ·  ·     (12× @ 3s)
KLEKANI:   [wind-up × N]  ·  ·  ·  ·  ·  ·                       (6× @ 3s)
UMR_MUZ:   [wind-up × N]  ···  —5s—  ···  —10s—  ···             (3 trojice)
UMR_ZENA:  [wind-up × N]  ···  —5s—  ···                          (2 trojice)
TEST:      [wind-up × N]  ·  ·  ·  ·                               (4× @ 1s)
```

Pattern player (`src/pattern_player.c`) je neblokující stavový automat: wind-up → údery → pauzy. Novou sekvenci nelze spustit, dokud běží předchozí.

## Hardware

### Deska a build

- **Čip:** RP2350**B** (Waveshare), board header `waveshare_rp2350_relay_6ch`
- **Flash:** 16 MB
- **Composite USB:** CDC + UAC2 (jediný kabel k Pi Zero OTG)

### GPIO ( [`include/board_config.h`](include/board_config.h) )

| Funkce | GPIO | Poznámka |
| ------ | ---- | -------- |
| REL1 (vačka / CH1) | 26 | REL2–REL6 = 27–31 |
| Onboard RGB WS2812 | 36 | Waveshare demo: `pio_set_gpio_base(16)`, WRGB, R→G→B @ 500 ms |
| I2S WS | 4 | Zapnout `KAPLICKA_ENABLE_I2S 1` po zapojení mic |
| I2S SCLK | 1 | |
| I2S DATA | 2 | Mono, SEL → GND |

Ve výchozím buildu je **I2S vypnutý** (`KAPLICKA_ENABLE_I2S=0`) — relé a RGB fungují i bez mikrofonu.

Detailní zapojení: [`wiring_and_bom.md`](wiring_and_bom.md).

## Funkce firmware

- **USB composite:** CDC (příkazy + eventy) + UAC2 (1× mono mikrofon, 16 kHz)
- **Autonomní zvonění** podle rozvrhu ve flash (až 16 záznamů)
- **Onboard RGB LED** — vizuální heartbeat (rychleji při přehrávání vzoru)
- **Debug přes USB CDC** — HEARTBEAT, příkazy STATUS/DEBUG/PING/RELAY
- **Pi Zero:** triggered nahrávání WAV celých sekvencí + analýza pro kalibraci

## Struktura repozitáře

```
kaplicka/
├── boards/waveshare_rp2350_relay_6ch.h   # RP2350B board header
├── CMakeLists.txt
├── main.c
├── usb_descriptors.c / tusb_config.h     # composite CDC + UAC2
├── src/
│   ├── i2s_capture.c       # PIO + DMA (volitelné)
│   ├── relay.c             # pulzní sepnutí REL1
│   ├── pattern_player.c    # stavový automat sekvencí + wind-up
│   ├── patterns.c          # POLEDNE / KLEKANI / UMR / TEST
│   ├── config_store.c      # flash persistace + CRC32
│   ├── scheduler.c         # denní rozvrh
│   ├── protocol.c          # CDC parser + eventy
│   ├── rgb_led.c           # onboard WS2812
│   └── debug.c / log.c
├── pio/i2s_rx.pio, ws2812.pio
├── pi-zero/
│   ├── sync_config.py      # čas + rozvrh + kalibrace → CDC
│   ├── bell_recorder.py      # daemon: EVENT → arecord WAV
│   ├── calibrate.py          # analýza úderů z WAV
│   └── schedule.yaml
└── scripts/fetch_pico_sdk.sh
```

## Rychlý start

### Stažení firmware

Nejjednodušší: stáhněte `kaplicka-*.uf2` z [Releases](https://github.com/fedurca/kaplicka/releases).

### Sestavení ze zdrojů

```bash
git clone https://github.com/fedurca/kaplicka.git
cd kaplicka
bash scripts/fetch_pico_sdk.sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

Výstup: `build/kaplicka.uf2` (release navíc `kaplicka-<verze>-<YYYYMMDD>.uf2`).

Požadavky: `gcc-arm-none-eabi`, `cmake`, `ninja` (nebo Make). Viz [`BUILDING.md`](BUILDING.md).

### Flash a debug

1. **BOOT + RESET** → zkopírovat `kaplicka.uf2` na disk `RPI-RP2`
2. Po startu onboard RGB LED krátce proběhne R→G→B, pak cykluje **R → G → B každých 500 ms**
3. Připojit externí napájení relé (7–36 V) pro cvakání vačky
4. Debug přes **USB CDC**:

```bash
ls /dev/cu.usbmodem*
screen /dev/cu.usbmodem14101 115200
```

V `screen` uvidíš `HEARTBEAT` každých 5 s. Test relé: `RELAY` nebo `CLICK`.

## CDC protokol

### Příkazy Pi → RP2350

| Příkaz | Popis |
| ------ | ----- |
| `TIME <unix>` | Synchronizace času z Pi Zero (NTP) |
| `PULSE <ms>` | Délka pulzu relé |
| `WINDUP <n>` | Počet wind-up otáček vačky |
| `INTERVAL <ms>` | Interval mezi údery (cíl 3000) |
| `RECORD <ms>` | Max délka WAV nahrávání pro Pi |
| `ADD HH:MM:SS PATTERN` | Přidat zvonění do rozvrhu |
| `CLEAR` | Smazat rozvrh |
| `SAVE` / `LOAD` | Flash persistace |
| `STATUS` | Aktuální stav včetně kalibrace |
| `PLAY <pattern>` | Okamžitě spustit vzor |
| `PING` | Test spojení (`PONG uptime=...`) |
| `RELAY` / `CLICK` | Jednorázové sepnutí REL1 (vačka) |
| `DEBUG` | Výpis runtime stavu |
| `DEBUG ON` / `DEBUG OFF` | Periodický HEARTBEAT |

### Eventy RP2350 → Pi

| Event | Popis |
| ----- | ----- |
| `EVENT SEQUENCE_START <ts> <seq_id> <pattern> <duration_ms>` | Pi spustí nahrávání celé sekvence |
| `EVENT STRIKE <ts> <seq_id> <strike_n>` | Značka jednotlivého úderu |
| `EVENT SEQUENCE_DONE <ts> <seq_id>` | Konec sekvence |

`duration_ms` v `SEQUENCE_START` zahrnuje wind-up, intervaly, pauzy a rezervu 2 s.

## Raspberry Pi Zero

```bash
pip3 install pyserial pyyaml numpy
python3 pi-zero/sync_config.py      # nahrát rozvrh a kalibraci
python3 pi-zero/bell_recorder.py    # daemon pro WAV nahrávky
python3 pi-zero/calibrate.py recordings/20260828_120000_TEST_0001.wav
```

Systemd unit: [`pi-zero/kaplicka-recorder.service`](pi-zero/kaplicka-recorder.service)

Příklad rozvrhu v [`pi-zero/schedule.yaml`](pi-zero/schedule.yaml):

```yaml
schedule:
  - time: "12:00:00"
    pattern: POLEDNE
calibration:
  wind_up_count: 3
  strike_interval_ms: 3000
  pulse_ms: 200
```

Výstup nahrávání:

```
/var/lib/kaplicka/recordings/
├── 20260828_120000_POLEDNE_0042.wav
└── 20260828_120000_POLEDNE_0042.wav.json
```

## Verzování a release

Projekt používá [Semantic Versioning](https://semver.org/). Verze v [`VERSION`](VERSION), historie v [`CHANGELOG.md`](CHANGELOG.md).

GitHub Actions build **release spouští jen push tagu** `v*.*.*` (ne každý push na `main`). CI na PR do `main` běží pro kontrolu před mergem.

```bash
# 1. bump VERSION + CHANGELOG, commit na main
git push origin main

# 2. tag na stejný commit → 1× build + GitHub Release
git tag -a v0.1.5 -m "Release v0.1.5"
git push origin v0.1.5
```

Ruční build: Actions → Build → Run workflow.

## Testovací plán

1. **Build + flash** → `lsusb` na Pi Zero ukáže CDC + Audio
2. **RGB heartbeat** — cyklování barev po bootu
3. **RELAY** — cvaknutí REL1 (s externím napájením relé)
4. **CDC:** `PLAY TEST` → 4 údery @ 1 s
5. **Kalibrace:** `calibrate.py` na TEST → `WINDUP`, `INTERVAL`
6. **Vzory:** POLEDNE, KLEKANI, UMR_MUZ, UMR_ZENA
7. **Flash:** rozvrh `12:00 POLEDNE`, `SAVE`, reboot
8. **Nahrávání:** `bell_recorder.py` → WAV + JSON
9. **USB audio** (s I2S): `arecord` zachytí zvuk zvonu

## Klíčová rozhodnutí

- **Composite USB** (CDC + UAC2) — jeden kabel k Pi Zero
- **Mono 16 kHz** — dostatečné pro zvon, minimální USB bandwidth
- **Autonomní provoz** — Pi nastaví a synchronizuje; zvonění běží i bez Pi
- **Wind-up + interval** — empiricky laditelné ve flash, ověřitelné analýzou WAV
- **Vzory jako data** — snadno rozšířitelné v `patterns.c`
- **Nahrávání celé sekvence** — jeden WAV na zvonění (~40 s), ne per-úder

## Licence

MIT — viz [LICENSE](LICENSE).
