# MiniSkidi V3.0 (PS4 controller)

Fork of [ProfBoots/MiniSkidi-V3.0](https://github.com/ProfBoots/MiniSkidi-V3.0) with a DualShock 4 / PS4 controller sketch.

* Video at [youtube.com/watch?v=dDfVdGGrf1k](https://www.youtube.com/watch?v=dDfVdGGrf1k)
* Kits at [professorboots.com/products/rc-skidsteer-kit-v3-0](https://professorboots.com/products/rc-skidsteer-kit-v3-0?utm_medium=product_shelf)
* Tutorial at [professorboots.com/a/members](https://professorboots.com/a/members) (If self sourcing the parts you'll need to pay for a membershp to unlock that specific course)
* [3D Printed RC SkidSteer V3.0 printables](https://www.printables.com/de/model/721244-3d-printed-rc-skidsteer-v30)

## Sketches

- `MiniSkidi_3.0` — original web / WiFi control
- `MiniSkidi_3.0_PS3_Controller` — original PS3 controller
- `MiniSkidi_3.0_PS4_Controller` — PS4 / DualShock 4 via [Bluepad32](https://github.com/ricardoquesada/bluepad32)

### PS4 pairing

1. Flash `MiniSkidi_3.0_PS4_Controller` with the Bluepad32 and ESP32Servo libraries.
2. If the pad was paired to a PlayStation, forget it on the console first.
3. Hold **Share + PS** until the light bar flashes, then wait for the ESP32 to connect.

### PS4 controls

| Input | Action |
| --- | --- |
| Left stick | Drive (skid steer) |
| Right stick Y | Arm up / down |
| **Triangle** / **Cross (X)** | Arm up / down (same as right stick) |
| L1 / R1 | Claw |
| L2 / R2 | Bucket |
| Right stick click (R3) | Aux lights toggle |

Arm motion starts at about half stick throw, and Triangle/Cross can be used instead of (or with) the stick.
