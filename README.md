# Chem-E-Car

<img src="images/car.webp" alt="Chem-E-Car competition vehicle" width="520" />

Built for the Chem-E-Car competition, where a small car powered by a chemical reaction must stop at a target distance, this controller uses a color sensor to detect the stopping reaction. After the start switch is pressed, the LED strip pulses green for three seconds. The Arduino then switches on the motor and watches the red, green and blue readings. Two consecutive readings below the thresholds trigger a stop.

Videos (in Bulgarian): [Video 1](https://www.instagram.com/reel/DbQCUUDxF5m) · [Video 2](https://www.instagram.com/reel/DfrzqcMt7Qg)

## What's Inside

| Connector | Device | Arduino Micro |
| --- | --- | --- |
| J1 | Ender 3 limit switch | D7 |
| J2 | 12-pixel WS2812B RGB strip | D5 |
| J3 | EZO-RGB color sensor | I²C |
| J4 | Motor relay contacts | D9 controls the relay |
| J6 | 9 V battery | Controller supply |

<img src="controller/render-layout.webp" alt="Arduino Micro controller board" width="520" />

<img src="cad/render-cad.webp" alt="Vehicle assembly" width="520" />

## Credits

Built with the [Yale Chem-E-Car](https://www.instagram.com/yalechemecar/) team. CAD design primarily by Gusty Jothaprasert.

## License

This project is licensed under the Creative Commons Attribution 4.0 International License (CC BY 4.0).

The Arduino sketch uses the [MIT License](firmware/LICENSE).
