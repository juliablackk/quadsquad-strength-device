# Electronics

![Wiring diagram](wiring_diagram.png)

## Parts
| Part | Notes |
|---|---|
| Arduino Uno | Main controller |
| DFRobot LCD Keypad Shield | 16x2 screen + 5 buttons, stacks on the Uno |
| HX711 load cell amplifier | Reads the load cell |
| 500 kg bellows compression load cell (WWA4M1C1) | Sits behind the center of the shin pad |
| Rechargeable 9V battery + charger | Charged outside the box |
| Power switch | On the electronics box |
| 3D-printed enclosure | Button labels: OK, <, + / −, N, R |

See the [bill of materials](../bom) for suppliers and prices.

## Connections
| From | To |
|---|---|
| Load cell red | HX711 E+ |
| Load cell black | HX711 E− |
| Load cell green | HX711 A+ |
| Load cell white | HX711 A− |
| HX711 VCC | Arduino 5V |
| HX711 GND | Arduino GND |
| HX711 DT | Arduino D2 |
| HX711 SCK | Arduino D3 |
| 9V battery (+ through power switch, −) | Arduino barrel jack |

The LCD shield uses pins D4–D9 (screen) and A0 (buttons), so don't connect anything else to them.

## Notes
- **Load cell wire order:** if readings go negative when the pad is pushed, the green and white wires are swapped.
- **Recalibrate after rewiring:** if the load cell or HX711 is ever replaced, recalibrate. See Section 7 of the [user manual](../docs/Quad_Squad_User_Manual.pdf).
- **Arduino library:** the code needs the "HX711" library by Bogdan Necula (Arduino IDE → Tools → Manage Libraries).
