# Engineering Drawings

All drawings were exported from the Onshape model (see the [cad](../cad) folder). Materials and quantities for each part are listed in the [bom](../bom) folder. Drawings match device version v1.0 (12/2026).

## Frame and Base (dimensions in inches)

The sit-on base is two layers of 3/4 in plywood, and the other eight parts are 6061 aluminum. 00_All_Drawings.pdf has all nine sheets in one file.

| Sheet | File | Part | Subsystem | Description |
|---|---|---|---|---|
| 1 | 01_L-Bracket.pdf | L-bracket | Pivot and angle lock | Connects an upright plate to the sit-on base. |
| 2 | 02_Backing_Bar.pdf | Backing bar | Pivot and angle lock | Tapped bar set into a pocket under the base. The base screws thread into it, which spreads the screw load over more of the wood. |
| 3 | 03_Base.pdf | Base | Sit-on base | 24 × 24 in base with pockets for the backing bars and slots for the thigh straps. |
| 4 | 04_Cell_Bridge.pdf | Cell bridge | Shin pad module | Connects the two pad walls and holds the load cell under the shin pad plate. |
| 5 | 05_Doubler_Plate.pdf | Doubler plate | Pivot and angle lock | Sits under the L-brackets and spreads the downward load into the base. |
| 6 | 06_Lever_Arm.pdf | Lever arm | Lever arm | Rotates on the pivot pin between the two upright plates and has eight pad position holes (10–17 in from the pivot). |
| 7 | 07_Pad_Wall.pdf | Pad wall | Shin pad module | One of two walls on either side of the lever arm. The pad pin passes through both walls and the arm at the selected pad position. |
| 8 | 08_Shin_Pad_Plate.pdf | Shin pad plate | Shin pad module | The plate the patient's shin pushes on. It slides on two guide pins and presses on the load cell. |
| 9 | 09_Upright_Plate.pdf | Upright plate | Pivot and angle lock | One of the two plates that hold the lever arm on the pivot pin. Has the four angle holes (0°, 30°, 60°, 90°). |

## Electronics Enclosure (dimensions in millimeters)

The electronics enclosure is 3D printed in PLA and holds the Arduino Uno, LCD keypad shield, HX711 amplifier, power switch, and rechargeable 9V battery. Its drawings are in the [electronics_box](electronics_box) folder. 00_All_Electronics_Box_Drawings.pdf has all seven sheets in one file, and the other files split the sheets by part.

| Sheet | File | Part | Subsystem | Description |
|---|---|---|---|---|
| 1–3 | 01_Box_Base.pdf | Box | Force measurement electronics | Main body of the enclosure. Sheet 1 shows the outside views, sheet 2 the inside layout, and sheet 3 sections A-A and B-B. |
| 4 | 02_Box_Door.pdf | Battery door | Force measurement electronics | Sliding door that closes the battery compartment. |
| 5 | 03_Button_Extender.pdf | Button extender | Force measurement electronics | Extends a button on the LCD keypad shield up through the lid so it can be pressed from outside the enclosure. |
| 6–7 | 04_Box_Lid.pdf | Lid | Force measurement electronics | Covers the box and has the LCD screen window and the six labeled button holes. Sheet 6 shows the underside and sheet 7 the outer dimensions and button layout. |

The wiring diagram is in the [electronics](../electronics) folder. See the Design History File, Section 5.2 (Engineering Drawings and Schematics) and Section 5.5.3 (Manufacturing and Assembly), for how the parts are assembled.
