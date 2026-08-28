# Changelog

Všechny významné změny tohoto projektu jsou dokumentovány v tomto souboru.

Formát vychází z [Keep a Changelog](https://keepachangelog.com/cs/1.1.0/) a projekt dodržuje [Semantic Versioning](https://semver.org/lang/cs/).

## [Unreleased]

## [0.1.6] - 2026-08-28

### Fixed

- RGB LED podle Waveshare **Onboard RGB LED Test Demo**: GPIO36, `pio_set_gpio_base(16)`, WRGB timing
- Cyklování R → G → B každých **500 ms** (150 ms při přehrávání vzoru)
- `PICO_PIO_USE_GPIO_BASE=1` pro správné PIO mapování pinů >31 na RP2350B

## [0.1.5] - 2026-08-28

### Fixed

- Build pro **RP2350B** (`waveshare_rp2350_relay_6ch` board header) místo `pico2` (RP2350A) — GPIO/PIO teď odpovídají Waveshare desce
- Onboard RGB LED na **GPIO0** (RGB_CTRL dle schématu), ne GPIO36 z externího demo
- WS2812 standardní GRB formát (800 kHz)

### Changed

- I2S mikrofon vypnutý ve výchozím buildu (`KAPLICKA_ENABLE_I2S=0`) dokud není zapojen
- HEARTBEAT/DEBUG ukazuje `relay_level=` a log při `RELAY`/`CLICK` pulzu

## [0.1.4] - 2026-08-28

### Fixed

- Správné GPIO dle Waveshare DEV_Config: REL1=GPIO26, RGB=GPIO36 (+ `pio_set_gpio_base(16)`)
- WS2812 WRGB formát a timing z vendor demo

### Added

- Příkazy `RELAY` / `CLICK` pro okamžitý test relé vačky

### Changed

- CI: release build jen na push tagu `v*.*.*`, ne duplicitně na `main` + tag

## [0.1.3] - 2026-08-28

### Fixed

- Debug přes USB CDC místo UART na GP0 (kolidoval s onboard RGB LED)
- RGB LED init přes `pio_claim_*`, boot self-test R→G→B

### Added

- Fronta logů + `HEARTBEAT` každých 5 s, init stage zprávy (`INIT rgb OK`, …)
- Příkaz `PING`, lepší `DEBUG` výpis včetně stavu RGB

## [0.1.2] - 2026-08-28

### Added

- Runtime debug: boot banner (UART + CDC), příkazy `DEBUG`, `DEBUG ON`/`DEBUG OFF`
- Onboard RGB LED: cyklování barev jako heartbeat (rychleji při přehrávání vzoru)
- `STATUS` a boot eventy obsahují build datum a build ID
- Release UF2 soubor pojmenovaný `kaplicka-<verze>-<YYYYMMDD>.uf2`

## [0.1.1] - 2026-08-28

### Fixed

- GitHub Actions build: Arm GNU Toolchain 13.3, Pico SDK 2.2.0, CXX language in CMake

## [0.1.0] - 2026-08-28

### Added

- Firmware pro Waveshare RP2350-Relay-6CH-W: autonomní zvonění s vačkou a wind-up kalibrací
- USB composite device: CDC (konfigurace/eventy) + UAC2 (1× I2S mikrofon @ 16 kHz)
- Vzory zvonění: `POLEDNE`, `KLEKANI`, `UMR_MUZ`, `UMR_ZENA`, `TEST`
- Persistace rozvrhu a kalibrace ve flash paměti
- Pi Zero nástroje: `bell_recorder.py`, `sync_config.py`, `calibrate.py`
- GitHub Actions build pro RP2350 (`pico2` board)

[0.1.4]: https://github.com/fedurca/kaplicka/releases/tag/v0.1.4
[0.1.3]: https://github.com/fedurca/kaplicka/releases/tag/v0.1.3
[0.1.2]: https://github.com/fedurca/kaplicka/releases/tag/v0.1.2
[0.1.1]: https://github.com/fedurca/kaplicka/releases/tag/v0.1.1
[0.1.0]: https://github.com/fedurca/kaplicka/releases/tag/v0.1.0
