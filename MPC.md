# BPM Samples: MPC-launcher (MPC OS 3.11+, Gen1 & Gen2)

Overlay-app voor de MPC terwijl je project op de achtergrond blijft draaien.  
**Status:** Getest op MPC One+ (Gen1) met Plugin Manager 3.0.1. *Nog niet getest op Gen2.*

## Vereisten (eenmalig)
Installeer [OpenMPC Plugin Manager 3.0.1](https://github.com) inclusief de display-add-in:
1. Plaats `plugin-manager` in `Launchers/` op je schijf en activeer **Enhancements** en **Launchers**.
2. Start de add-in via het **Mode**-menu. **Let op:** je MPC herstart eenmalig; sla je werk eerst op. (Niet ondersteund door Akai.)

## Installatie & gebruik
* **Installeren:** Pak `bpm-samples/` uit de zip naar `Launchers/`, herstart, en open de tegel via **Mode**.
* **Bediening:** Opent beeldvullend. Gebruik het datawiel voor het tempo en **EXIT** / **MENU** om te sluiten.
* **Waarschuwing:** Raak de Q-Links niet aan; deze sturen nog steeds de onderliggende MPC-software aan.

## Zelf bouwen
```bash
sudo apt install qemu-user binutils gcc
pip install ziglang==0.13.0 pillow
sh build.sh && sh test.sh
```

## Hardware-checklist (MPC One+)
* [x] Schermoriëntatie en touchscreen werken correct.
* [x] Audio en sequencer lopen ongestoord door.
* [x] Berekening klopt (`120 BPM` / `44.1 kHz` / `1 Bar` = `88200`; start `1000` -> eind `89200`).
* [x] Navigatie (**EXIT**, **MENU**, datawiel) werkt en Plugin Manager heropent normaal.

> **Problemen oplossen:** Logs staan in `Launchers/bpm-samples/log.txt` (of `/data/bpm-samples-log.txt` bij een read-only schijf). Herstart de MPC als het beeld vastloopt.
