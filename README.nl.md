# Ultimaker-penplotter

[English](README.md) | **Nederlands**

Een afgeschreven Ultimaker, omgebouwd tot penplotter. De printer komt van [Firda Sneek](https://www.firda.nl/) (2026). De school verving de Ultimakers door Bambu Lab P2S-printers. Bij dit exemplaar was de bedverwarming kapot, dus het frame en de stappenmotoren zijn hergebruikt om op papier te tekenen.

In de projectdocumenten heet de machine een Ultimaker 2S. Op de behuizing staat Ultimaker 2+.

## Wat hij doet

De machine beweegt een pen over een vel papier.

- De **X-as** gaat van links naar rechts.
- De **Y-as** gaat van voor naar achter.
- De **Z-as** tilt de pen op en zet hem op het papier.

Eindschakelaars geven elke as een nulpunt en stoppen de motoren aan de rand van het frame, zodat ze niet voorbij de mechanica draaien.

Hij kan alle drie de assen homen en een vierkant van 5 × 5 cm tekenen zonder het papier te scheuren. Het hoofddoel is tekst schrijven. Dat werkt nog niet. Bij de tests van 30 november en 8 december 2026 is het schrijven van een naam mislukt (test TC-07). Asbeweging, homing en het vierkant zijn wel geslaagd.

## Demo

GitHub speelt geen video af in een README. De foto is een still van de plotter die krabbels maakt. **Klik erop om de video te openen** uit de map [`Videos`](Videos).

<a href="Videos/pen%20ploter%20making%20doodles.MP4">
  <img src="Pictures/Pen%20plotter%20made%20doodles%20V2.JPEG" alt="Penplotter die krabbels maakt. Klik om de video af te spelen." width="720">
</a>

[Speel de krabbelvideo af](<Videos/pen ploter making doodles.MP4>)

Andere clips in dezelfde map: het eerste prototype met twee stappenmotoren, één losse stappenmotor, en de plotter die een vierkant tekent.

## Hardware

| Onderdeel | In dit project |
| --- | --- |
| Frame | Ultimaker 2+ / 2S. Verwarmd bed eraf, papier ervoor in de plaats |
| Motoren | NEMA 17-stappenmotoren die bij de printer zaten |
| Drivers | TMC2209, één per as |
| Besturing | Arduino Uno, geprogrammeerd in Arduino C |
| Eindschakelaars | De originele limit switches van de printer |
| Voeding | 24 V, 2 A |

De printkop is aangepast zodat er een pen in past.

![Bedrading: Arduino Uno, drie TMC2209-drivers, drie stappenmotoren, drie eindschakelaars en een voeding.](Schematics/pen-plotter-project.png)

De printer vóór de ombouw:

<img src="Pictures/how%20the%20printer%20was%20before.JPEG" alt="De Ultimaker 2+ voordat hij een penplotter werd." width="720">

## In deze repository

- [`Documentation`](Documentation) — plan van aanpak en ontwerpdocument, en het testplan met resultaten
- [`Schematics`](Schematics) — bedradingsschema
- [`Pictures`](Pictures) — de printer vóór de ombouw, het breadboard-prototype, en tekeningen van de plotter
- [`Videos`](Videos) — beweging van het prototype en de plotter aan het tekenen

De Arduino-sketch staat niet in deze repository. Het testplan beschrijft een menu waarmee testcases TC-01 t/m TC-07 apart of achter elkaar gestart kunnen worden.

## Auteur

Frank Aukema. Schoolproject op Firda Sneek, november–december 2026.
