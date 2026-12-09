# Ultimaker Pen Plotter

**English** | [Nederlands](README.nl.md)

A retired Ultimaker, rebuilt as a pen plotter. The printer came from [Firda Sneek](https://www.firda.nl/) in 2026, after the school replaced its Ultimakers with Bambu Lab P2S machines. On this one the heated bed had failed, so the frame and stepper motors were kept and used to draw on paper.

The project documents call the machine an Ultimaker 2S. The badge on the printer reads Ultimaker 2+.

## What it does

The machine moves a pen across a sheet of paper.

- The **X-axis** travels left and right.
- The **Y-axis** travels from front to back.
- The **Z-axis** lifts the pen and lowers it onto the paper.

Limit switches give each axis a zero position and stop the motors at the edge of the frame, so they do not drive past the mechanics.

It can home all three axes and draw a 5 × 5 cm square without tearing the paper. The main goal is to have it write text. That part does not work yet. In the tests of 30 November and 8 December 2026, writing a name failed (test TC-07). Axis movement, homing, and the square all passed.

## Demo

GitHub does not play video inside a README. The photo is a still of the plotter making doodles. **Click it to open the video** from the [`Videos`](Videos) folder.

<a href="Videos/pen%20ploter%20making%20doodles.MP4">
  <img src="Pictures/Pen%20plotter%20made%20doodles%20V2.JPEG" alt="Pen plotter making doodles. Click to play the video." width="720">
</a>

[Play the doodle video](<Videos/pen ploter making doodles.MP4>)

Other clips in the same folder: the first prototype with two stepper motors, a single stepper moving, and the plotter drawing a square.

## Hardware

| Part | Used here |
| --- | --- |
| Frame | Ultimaker 2+ / 2S. Heated bed removed, paper put in its place |
| Motors | NEMA 17 steppers that came with the printer |
| Drivers | TMC2209, one per axis |
| Controller | Arduino Uno, programmed in Arduino C |
| Endstops | The printer's original limit switches |
| Power | 24 V, 2 A supply |

The print head is adapted so a pen can be mounted in it.

![Wiring: Arduino Uno, three TMC2209 drivers, three stepper motors, three limit switches, and a bench supply.](Schematics/pen-plotter-project.png)

The printer before the conversion:

<img src="Pictures/how%20the%20printer%20was%20before.JPEG" alt="The Ultimaker 2+ before it was converted into a pen plotter." width="720">

## In this repository

- [`Documentation`](Documentation) — plan of approach and design document, and the test plan with results
- [`Schematics`](Schematics) — wiring diagram
- [`Pictures`](Pictures) — the printer before conversion, the breadboard prototype, and drawings the plotter made
- [`Videos`](Videos) — prototype motion and the plotter drawing

The Arduino sketch is not in this repository. The test plan describes a menu that runs test cases TC-01 through TC-07 one at a time or all in a row.

## Author

Frank Aukema. School project at Firda Sneek, November–December 2026.
