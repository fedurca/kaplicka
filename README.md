# Kaplicka

Autonomní ovladač zvonu na kapličce pro **Waveshare RP2350-Relay-6CH-W** s USB zvukovkou pro Raspberry Pi Zero.

Firmware v C rozhoupává zvon vačkou na 12V motoru (přes autorelé a cyklovač stěrače), přehrává liturgické vzory zvonění a streamuje zvuk z I2S mikrofonu do Pi Zero jako USB audio zařízení. Konfigurace a synchronizace času probíhá přes USB CDC serial.

[![Build](https://github.com/fedurca/kaplicka/actions/workflows/build.yml/badge.svg)](https://github.com/fedurca/kaplicka/actions/workflows/build.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![SemVer](https://img.shields.io/badge/semver-0.1.4-green.svg)](https://semver.org)

## Funkce

- **USB composite**: CDC (příkazy + eventy) + UAC2 (1× mono mikrofon, 16 kHz)
- **Autonomní zvonění** podle rozvrhu uloženého ve flash
- **Kalibrace vačky**: `WINDUP` (rozhoupání před prvním úderem), `INTERVAL` (3000 ms mezi údery)
- **Vzory zvonění**: `POLEDNE` (12×), `KLEKANI` (6×), `UMR_MUZ`, `UMR_ZENA`, `TEST` (4× @ 1 s)
- **Pi Zero**: triggered nahrávání WAV celých sekvencí + analýza pro kalibraci

## Rychlý start

### Stažení firmware

Nejjednodušší: stáhněte `kaplicka.uf2` z [Releases](https://github.com/fedurca/kaplicka/releases).

### Sestavení ze zdrojů

```bash
git clone https://github.com/fedurca/kaplicka.git
cd kaplicka
bash scripts/fetch_pico_sdk.sh
cmake -S . -B build -G "Unix Makefiles"
cmake --build build -j
```

Výstup: `build/kaplicka.uf2` (release navíc `kaplicka-<verze>-<YYYYMMDD>.uf2`)

Požadavky: `gcc-arm-none-eabi`, `cmake`, `make`.

### Flash

Na RP2350: BOOT + RESET → zkopírovat `kaplicka.uf2` na disk `RPI-RP2`. Po startu onboard RGB LED krátce blikne R→G→B a pak cykluje barvy.

Debug výstup jde přes **USB CDC** (ne UART na GP0 – ten je RGB LED):

```bash
ls /dev/cu.usbmodem*
screen /dev/cu.usbmodem14101 115200
```

V `screen` uvidíš `HEARTBEAT` každých 5 s. Příkazy: `PING`, `STATUS`, `DEBUG`, `PLAY TEST`.

## CDC příkazy

| Příkaz | Popis |
|--------|-------|
| `TIME <unix>` | Synchronizace času z Pi Zero |
| `WINDUP <n>` | Počet otáček vačky před prvním úderem |
| `INTERVAL <ms>` | Interval mezi údery (typicky 3000) |
| `ADD HH:MM:SS PATTERN` | Přidat zvonění do rozvrhu |
| `PLAY TEST` | Okamžitě spustit vzor |
| `PING` | Test spojení (`PONG uptime=...`) |
| `RELAY` / `CLICK` | Jednorázové sepnutí REL1 (vačka) |
| `DEBUG` | Výpis runtime stavu (verze, uptime, player, USB, RGB) |
| `DEBUG ON` / `DEBUG OFF` | Periodický debug výpis každých 10 s |
| `SAVE` / `LOAD` | Uložit / načíst flash |
| `STATUS` | Výpis stavu |

Eventy RP2350 → Pi: `EVENT SEQUENCE_START`, `EVENT STRIKE`, `EVENT SEQUENCE_DONE`.

## Pi Zero

```bash
pip3 install pyserial pyyaml numpy
python3 pi-zero/sync_config.py      # nahrát rozvrh
python3 pi-zero/bell_recorder.py    # daemon pro WAV nahrávky
python3 pi-zero/calibrate.py path/to/recording.wav
```

Systemd unit: [`pi-zero/kaplicka-recorder.service`](pi-zero/kaplicka-recorder.service)

## Verzování

Projekt používá [Semantic Versioning](https://semver.org/). Aktuální verze je v souboru [`VERSION`](VERSION), historie v [`CHANGELOG.md`](CHANGELOG.md).

### Release (tag na main, jeden CI build)

GitHub Actions build **release spouští jen push tagu** `v*.*.*` (ne každý push na `main`). Tag vždy ukazuje na commit na `main`.

```bash
# 1. bump VERSION + CHANGELOG, commit na main
git push origin main

# 2. tag na stejný commit a push tagu → 1× build + GitHub Release
git tag -a v0.1.4 -m "Release v0.1.4"
git push origin v0.1.4
```

Nebo v jednom kroku (pořád jeden CI běh):

```bash
git push origin main v0.1.4
```

CI na PR do `main` běží pořád pro kontrolu před mergem. Ruční build: Actions → Build → Run workflow.

## Zapojení

Viz [`wiring_and_bom.md`](wiring_and_bom.md). GPIO pro relé a I2S lze upravit v [`include/board_config.h`](include/board_config.h).

## Související projekty

Vychází z [het68](https://github.com/fedurca/het68) (USB I2S zvukovka).

## Licence

MIT – viz [LICENSE](LICENSE).
