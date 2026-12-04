# Engineering Drawings

All drawings were exported from the Onshape model (see the [cad](../cad) folder). Materials and quantities for each part are listed in the [bom](../bom) folder. Drawings match device version v1.0 (12/2026).

The drawings are split into two sets: the frame and base (files 00–09) and the electronics enclosure (files 10–14). Each set has one combined PDF with every sheet, followed by a separate PDF for each part.

## Frame and Base (dimensions in inches)

The sit-on base is two layers of 3/4 in plywood, and the other eight parts are 6061 aluminum.

| File | Sheet | Part | Subsystem | Description |
|---|---|---|---|---|
| 00_All_Drawings.pdf | 1–9 | All frame and base parts | — | All nine sheets in one file. |
| 01_L-Bracket.pdf | 1 | L-bracket | Pivot and angle lock | Connects an upright plate to the sit-on base. |
| 02_Backing_Bar.pdf | 2 | Backing bar | Pivot and angle lock | Tapped bar set into a pocket under the base. The base screws thread into it, which spreads the screw load over more of the wood. |
| 03_Base.pdf | 3 | Base | Sit-on base | 24 × 24 in base with pockets for the backing bars and slots for the thigh straps. |
| 04_Cell_Bridge.pdf | 4 | Cell bridge | Shin pad module | Connects the two pad walls and holds the load cell under the shin pad plate. |
| 05_Doubler_Plate.pdf | 5 | Doubler plate | Pivot and angle lock | Sits under the L-brackets and spreads the downward load into the base. |
| 06_Lever_Arm.pdf | 6 | Lever arm | Lever arm | Rotates on the pivot pin between the two upright plates and has eight pad position holes (10–17 in from the pivot). |
| 07_Pad_Wall.pdf | 7 | Pad wall | Shin pad module | One of two walls on either side of the lever arm. The pad pin passes through both walls and the arm at the selected pad position. |
| 08_Shin_Pad_Plate.pdf | 8 | Shin pad plate | Shin pad module | The plate the patient's shin pushes on. It slides on two guide pins and presses on the load cell. |
| 09_Upright_Plate.pdf | 9 | Upright plate | Pivot and angle lock | One of the two plates that hold the lever arm on the pivot pin. Has the four angle holes (0°, 30°, 60°, 90°). |

## Electronics Enclosure (dimensions in millimeters)

The electronics enclosure is 3D printed in PLA and holds the Arduino Uno, LCD keypad shield, HX711 amplifier, power switch, and rechargeable 9V battery. The box and lid each need more than one sheet, so their PDFs have multiple pages.

| File | Sheets | Part | Subsystem | Description |
|---|---|---|---|---|
| 10_All_Electronics_Box_Drawings.pdf | 1–7 | All enclosure parts | Force measurement electronics | All seven sheets in one file. |
| 11_Box_Base.pdf | 1–3 | Box | Force measurement electronics | Main body of the enclosure. Sheet 1: outside views. Sheet 2: inside layout. Sheet 3: sections A-A and B-B. |
| 12_Box_Door.pdf | 4 | Battery door | Force measurement electronics | Sliding door that closes the battery compartment. |
| 13_Button_Extender.pdf | 5 | Button extender | Force measurement electronics | Extends a button on the LCD keypad shield up through the lid so it can be pressed from outside the enclosure. |
| 14_Box_Lid.pdf | 6–7 | Lid | Force measurement electronics | Covers the box and has the LCD screen window and the six labeled button holes. Sheet 6: underside. Sheet 7: outer dimensions and button layout. |

The wiring diagram is in the [electronics](../electronics) folder. See the Design History File, Section 5.2 (Engineering Drawings and Schematics) and Section 5.5.3 (Manufacturing and Assembly), for how the parts are assembled.
