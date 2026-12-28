# BPM Samples: MPC-launcherapp als overlay (MPC OS 3.11+, Gen1 en Gen2)

De MPC-software blijft draaien; je project blijft open en speelt door. Getest op een MPC One+ (Gen1) met Plugin Manager 3.0.1: openen, aanraken, rekenen en EXIT. **Nog niet getest op Gen2-hardware.**

## Vereist (eenmalig)
Plugin Manager 3.0.1 van OpenMPC met zijn display-add-in: https://github.com/open-mpc/plugin-manager
1. Zet de map `plugin-manager` in `Launchers/` op een schijf, schakel Enhancements (en Launchers) in.
2. Open Plugin Manager uit het Mode-menu en kies de display-add-in installeren. **De MPC herstart dan één keer: bewaar eerst.**
De add-in wijzigt hoe MPC opstart en wordt niet door Akai ondersteund.
Zonder add-in doet deze app niets (ze stopt de MPC nooit).

## Installeren
Kopieer `bpm-samples/` uit `bpm-samples-launcher.zip` naar `Launchers/`, herstart, tik op de tegel in het Mode-menu.

## Bediening
Volledig scherm over de MPC (geen klein zwevend venster). Sluiten: EXIT, of MENU/MAIN. Datawiel = tempo.
**Draai niet aan de Q-Links:** die gaan nog naar de MPC en kunnen je project wijzigen.

## Bouwen en testen
    sudo apt install qemu-user binutils gcc
    pip install ziglang==0.13.0 pillow
    sh build.sh && sh test.sh

## Test op de MPC (eerst met een leeg project)
- [ ] App verschijnt rechtop; aanraken klopt.
- [ ] Sequencer blijft hoorbaar doorspelen bij openen, gebruiken en sluiten.
- [ ] 120 / 44.1k / 1 Bar = 88200; Start 1000 geeft End 89200.
- [ ] EXIT, MENU en datawiel werken; daarna opent Plugin Manager nog normaal.
- Log: `Launchers/bpm-samples/log.txt` (bij een alleen-lezen schijf: `/data/bpm-samples-log.txt`). Beeld blijft hangen: uit- en aanzetten.
