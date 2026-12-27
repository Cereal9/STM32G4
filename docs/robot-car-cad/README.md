# Robot car CAD

![Four views of the car](preview.png)

Full-size model of the car: frame, wheels, steering, battery and electronics. About 38 in long and 95 lb before wiring. Exported 2026-12-27 from the live model, which is private: https://claude.ai/artifact/VVSEQJgZmJNP2GGb7ZGBrn

It replaces the older browser model in `../robot-car-model/`.

| File | What it is |
| --- | --- |
| `robot-car.step` | The whole car as solids, for any CAD program (FreeCAD, Fusion 360, Onshape) |
| `build-steps.md` | Shopping list, cutting, assembly and wiring steps |
| `templates.pdf` | Full-size drilling and cutting templates. Print at 100% and check the scale before you cut |
| `source/` | The model's own text files, one per part. `main.asm.txt` puts them together |

The live model is the source of truth. Re-export these files when it changes.

## What the firmware needs to know

| Item | Value |
| --- | --- |
| Wheelbase | 28 in |
| Front kingpin spacing | 27.5 in |
| Rear tires | 10 in, 60/70-6.5, one hub motor each |
| Steering lock | -18 to +25 degrees at the right wheel |
| Steering | Wiper motor through a BTS7960, angle from an AS5600 over I2C |
| Drives | Two ODrive S1s on CAN, left then right, 120 ohm at the CAN Pal and at the right drive |
| Custom PCB mount | Four M3 holes, 92 x 60 mm apart, in place of the Nucleo tray |

## Not settled yet

Nothing here has been built. Measure the real parts before cutting or drilling.

- Hub motor width, axle length and cable exit are guesses. So are the spindle, converter, contactor, BTS7960 and wiper motor hole spacings.
- There is no brake. The e-stop only cuts power, so the car can still roll.
- One brace bolt head sits about 1/16 in from each rear motor.
- The 42 V terminals have no cover, so keep it dry.
- The strength tests cover slow hits only, not a fast curb strike.
- Firmware must stop the car when the remote or Pi link drops. Use the ODrive watchdog as well.
- The main fuse must be rated for 58 V DC or more, and the contactor needs a precharge resistor that the e-stop also cuts.

Have someone qualified check the design, above all the battery wiring, before it is powered or driven.
