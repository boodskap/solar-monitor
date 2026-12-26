# Solar Monitor

A small battery monitor that shows what your rooftop solar panels make: the power now, the energy today and the energy in total. It also warns you when the inverter has stopped. A light sensor on the solar meter counts the flashes of its kWh light, or a clamp around the inverter's insulated output wire gives an estimate. It reports by LoRa to a [home receiver](https://github.com/boodskap/lora-receiver) or to a LoRaWAN gateway.

![Solar monitor with its snap-out battery pack, a clamp and the meter's light sensor](docs/images/solar_monitor.png)

![Top and bottom of the circuit board](docs/images/pcb.png)

![The board with the radio boards on it](docs/images/pcb_assembled.png)

*The housing is 84 × 90 × 24 mm. The blue clamp is a bought part.*

> [!CAUTION]
> **Mains voltage and solar panels can kill.** The panels' DC wires stay live in daylight, even with every switch off. This monitor never goes near them. A clamp goes inside the AC distribution box, so have a licensed electrician fit it. Read [Safety](#safety) first. The light sensor needs none of this and is useful by itself.

> [!NOTE]
> This is an open-source prototype, shared for you to build, learn from and improve. The programs are tested on a computer, and trying them on real boards is the next step. Please review the design for your own needs and use it at your own discretion. If you build one, we'd love to hear how it goes. Companies are welcome to take it further: see [To make this a product](#to-make-this-a-product).
>
> **This product works with mains power or safety. Have a qualified person check it before use, and don't rely on it as your only protection.**

## What it does

- **Power, energy today and energy in total**, every 15 minutes.
- **A warning when nothing is made for 20 hours.** No night in India is that long, so the inverter has stopped, tripped or lost its mains.
- **"Today" without a clock.** The first sun after a long quiet stretch begins a new day. In the evening you still see what the day made.
- **Works with any grid-tied inverter**, because it does not need the inverter's own app, Wi-Fi or data port.
- **Long battery life, and easy to charge.** It should run for about a year. The battery pack snaps out and charges from any USB-C cable and charger.
- **Two ways to report.** It uses the [LoRa Receiver](https://github.com/boodskap/lora-receiver), which can pass its reports on to [Boodskap](https://boodskap.io), an IoT platform, or a LoRaWAN gateway. You can switch later without opening it.

It has no solar panel of its own, although it is about solar. Meters and distribution boxes are mostly indoors or shaded, and a small panel cannot keep up there.

## Contents

[How it fits together](#how-it-fits-together) · [Where it goes](#where-it-goes) · [Safety](#safety) · [Accuracy](#how-accurate-it-is) · [Parts and cost](#parts-and-cost) · [Printing](#printing) · [Wiring](#wiring) · [Circuit board](#circuit-board) · [Loading the firmware](#loading-the-firmware) · [Assembly](#assembly-and-mounting) · [Setting it up](#setting-it-up) · [Battery](#battery) · [LoRaWAN](#using-a-lorawan-gateway) · [Limits](#limits-and-cautions) · [Packaging](#packaging) · [To make this a product](#to-make-this-a-product)

## How it fits together

![Cutaway of the solar monitor on the wall beside a solar meter, with its light sensor on the meter's window](docs/images/cutaway.png)

This is way A, the light sensor. With clamps, their cables use the other three holes.

![Exploded view of the solar monitor with every printed part and the main bought parts named](docs/images/exploded.png)

The pictures are drawn from the 3D model. Small details on the bought boards are simplified.

## Where it goes

![Where the light sensor and the clamp go, on the AC side of the inverter](docs/images/where_it_goes.png)

| | A: light sensor | B: clamp |
|---|---|---|
| Needs | A meter that counts only the solar output, with a flashing kWh light. Many state rules ask for one, but not every home has it. | The inverter's AC output wire, inside the AC distribution box |
| Contact with the mains | None | None, but the box has to be opened |
| Who fits it | You | A licensed electrician |
| How good | The meter's own count | An estimate |

**Choose A if you have such a meter.** Do not use the net meter at the main board: its light flashes for power going both ways. With both A and B, the light gives the numbers and the clamp is shown beside them.

For a three-phase inverter, use the light, or three clamps, one on each phase.

## Safety

Nothing in this design connects to the mains or to the panels. A clamp only closes around the outside of an insulated wire. The danger is in opening the box to reach that wire.

- **Never work on the DC side:** the panels, their plugs, the DC switch, the DC box and the wires from the roof. They carry hundreds of volts whenever it is light, and no switch in the house changes that. Pulling such a plug under load can draw an arc that does not go out by itself. A clamp there would read nothing anyway, because it only feels alternating current.
- **Use a licensed electrician** for the clamp. The wire there is fed **from two sides**: the inverter and the mains. Both have to be switched off, kept from being switched on again, and the wires tested dead. Inverters also hold a charge for some minutes, so follow the waiting time on their label. An inverter with a battery can keep its output live by itself.
- **Clamp insulated wires only.** Never strip, cut or join a mains wire for this, and never clamp bare metal or a busbar.
- **Keep the clamps' leads away from mains wires and terminals.** Their thin insulation is not made to touch them. Give them their own insulating sleeve and their own cable entry, and tie them down.
- **The cover of the box must close** without squeezing any wire, and an outdoor box must stay as watertight as it was. If the clamp does not fit inside with the cover on, do not use it there.
- **Buy the right clamp.** The SCT-013-**030** and SCT-013-**060** have their load resistor inside. The SCT-013-**000** has none, and its open lead can reach a dangerous voltage.
- **Keep the monitor itself outside the box**, on the wall beside it, out of rain and sun, and half a metre or more from the inverter, which gets hot.
- **Do not open the monitor or plug USB into its XIAO board** while a clamp is on a live wire. Charging the pack is a different matter: it leaves the monitor completely.
- **The meter belongs to your supplier.** Stick the light sensor only on the outside of its window. Never open the meter, break a seal, or cover its display or its reading port, and ask your supplier if you are not sure that it is allowed.
- **It is not a safety device.** It does not detect arcs, earth faults or fire, and it does not say that a wire is dead. No power on the display does not mean no voltage.

## How accurate it is

| | What it is | How far off |
|---|---|---|
| **Light sensor** | The meter's own count | The same as the meter, as long as every flash is seen. Flashes while the battery pack is out are not counted. |
| **Clamp** | An estimate | Perhaps 5 to 10% in good sun, and more in weak light. After [tuning](#tuning-a-clamp), less. |

The figure for the clamp is our estimate, not a measurement. This is what choosing a clamp without a connection to the mains costs:

- **The voltage is assumed**, 230 V at first. Solar power pushes it up, often to 240 V or more. The inverter's display shows the real one.
- **So is the power factor.** An inverter is close to 100% in good sun and lower in weak light.
- **At night a clamp feels the inverter's own current**, which is not made by the sun. That can look like 100 or 200 W. So anything below a set number of watts counts as nothing. What the panels make below that is lost: very little on a good day, and in our computer test up to 6% on a very dull one, or a sixth with a four-hour power cut as well.
- **It looks every 20 seconds** and takes the power as steady in between. That evens out over a day of passing clouds.

**Today** begins with the first power after 6 hours of nothing. A power cut stops the inverter, so a cut longer than that would wrongly begin a new day. You can change the 6 hours.

Neither way is made for billing or for claiming a subsidy.

## Parts and cost

Prices were on the shops' pages in December 2026, with GST and without delivery. Those marked *est.* are our estimates.

**For every monitor**

| Part | Number | About ₹ |
|---|---|---|
| Seeed XIAO nRF52840 with Wio-SX1262 radio, kit ([Robocraze](https://robocraze.com/products/seeed-studio-xiao-nrf52840-module-wio-sx1262-kit-for-meshtastic)). Check that its antenna is for 865 to 868 MHz | 1 | 1,519 |
| LiPo cell 103450, 3.7 V 1800 mAh, **with protection board, at most 50.5 mm long over everything** ([Probots](https://probots.co.in/3-7v-1800mah-lipo-battery-103450-open-ended.html)) | 1 | 339 |
| TP4056 charger board with USB-C and protection ([Robocraze](https://robocraze.com/products/tp4056-battery-charger-c-type-module-with-protection-1)). Or our own [board with a temperature sensor](https://github.com/boodskap/lora-receiver/tree/main/hardware/battery-pack-pcb), which stops charging when the cell is too hot or cold. Nobody has made or tested that one yet | 1 | 18 |
| Magnetic spring contact pair, 2-pin ([Probots](https://probots.co.in/2p-magnetic-spring-loaded-pogo-pin-male-female-connector-socket-2-54-mm-pitch-dip.html)) | 1 pair | 149 |
| Resistor 220 kΩ and capacitor 47 nF. Fit these even without a light sensor | 2 | 10 est. |
| Perforated board, 34 × 28 mm | 1 | 40 est. |
| Screws M2.5 × 8: 4 countersunk in **nylon** for the lid, 5 pan head | 9 | 60 est. |
| Wall screws, with plugs: 2 pan head of 4 mm, and 2 countersunk of 3.5 mm | 4 | 30 est. |
| Foam tape, black double-sided tape, wire, heat-shrink, 2 cable ties | | 30 est. |
| PETG filament | 80 g | 80 est. |
| **Together** | | **2,275** |

> **The battery cell's length:** ask the shop for it or measure it before you buy several: many are 51 to 54 mm and do not fit. Never press, bend or fold a cell to make it fit. If yours is longer, take type 103048 (48 x 30 x 10 mm, about 1500 mAh) or 103040 (40 x 30 x 10 mm, 1200 mAh), also with a protection board. The battery then lasts about a sixth or a third less.

**A: for the light sensor, add**

| Part | Number | About ₹ |
|---|---|---|
| Vishay TEPT5700 light sensor, 5 mm ([Tanotis](https://www.tanotis.com/products/vishay-tept5700-phototransistor-570-nm-50-deg-100-mw-2-pins-t-1-3-4-5mm)) | 1 | 53 |
| Shielded two-core cable, 4 mm | 2 m | 60 est. |
| 3.5 mm screw terminal, 2-way | 1 | 15 est. |

**B: for clamps, add**

| Part | Number | About ₹ |
|---|---|---|
| Clamp SCT-013-**030**, 30 A, 1 V output ([Robocraze](https://www.robocraze.com/non-invasive-sct-013-30a-ac-sensor-split-core-current-transformer)). Above 6 kW on one phase, use the SCT-013-**060**, about ₹441 ([Evelta](https://evelta.com/non-invasive-ac-current-sensor-sct-013-060-60a-max/)) | 1, or 3 for three phases | 311 each |
| ADS1115 converter board ([Robocraze](https://robocraze.com/products/16-bit-i2c-4-channel-ads1115-module)) | 1 | 149 |
| 3.5 mm screw terminal, 2-way | 1 for each clamp | 15 each, est. |
| Resistors 2 × 470 kΩ, 3 × 1 kΩ. Capacitor 10 µF ceramic | 6 | 30 est. |

| Kit | About ₹ |
|---|---|
| **A: light sensor** | **2,400** |
| **B: one clamp**, single phase | **2,780** |
| **B: three clamps**, three phases | **3,430** |

An electrician's visit for the clamps is extra. The perforated board, the terminals, the resistors, the capacitors and the ADS1115 board above are for wiring by hand. With the [circuit board](#circuit-board), its own [parts list](hardware/pcb/fabrication/solar_monitor_parts_list.csv) takes their place, with four M2 × 5 mm screws and a ready-made JST PH 2-pin lead for the battery.

**Measure the contacts and the charger board before you print.** The shops do not state their sizes. If yours differ, change `contact_l` and `contact_w` in the case, or `board_l` in the pack shell in [`hardware/source`](hardware/source), or edit the [STEP files](hardware/step).

## Printing

Print in PETG or ASA, with 0.2 mm layers and 4 walls. The files lie the right way up and need no supports. PLA is a poor choice, because the charger gets warm and the latch bends. [`solar_monitor_print.3mf`](hardware/solar_monitor_print.3mf) has all of them laid out with their settings, with two plugs.

| File | What it is | Infill |
|---|---|---|
| [`case.stl`](hardware/stl/case.stl) | Goes on the wall and holds everything | 25% |
| [`lid.stl`](hardware/stl/lid.stl) | Covers the electronics, with a sun and the cables' names | 30% |
| [`pack_shell.stl`](hardware/stl/pack_shell.stl), [`pack_cover.stl`](hardware/stl/pack_cover.stl) | The battery pack. Print two pairs if you want a spare pack | 30%, 60% |
| [`cable_bar.stl`](hardware/stl/cable_bar.stl) | Clamps the cables | 100% |
| [`cable_hole_plug.stl`](hardware/stl/cable_hole_plug.stl) | Closes a cable hole that you do not use. Print one for each: 3 with the light sensor alone, 3 with one clamp alone, 2 with both | 100% |
| [`meter_head.stl`](hardware/stl/meter_head.stl), [`meter_cap.stl`](hardware/stl/meter_cap.stl) | Holds the light sensor on the meter. Print these in **black**. Not needed for clamps alone | 100% |

**Printed before 25 December 2026, 23:00 India time?** Print the pack shell, the pack cover and the case again, all three together. The older ones had screw holes that were missing or too short, a weaker latch and only two wall screws. The new case also has posts for the circuit board.

STEP files for other CAD programs are in [`hardware/step`](hardware/step), and the design's source is in [`hardware/source`](hardware/source).

## Wiring

Also as [a PDF](docs/wiring_diagram.pdf) for printing.

![Solar monitor wiring diagram with every part named](docs/images/solar_monitor_wiring.png)

> [!IMPORTANT]
> **Cut the XIAO's D0 pin before you join the two boards.** The radio board has a 10 kΩ resistor from D0 to 3V3, and a small button from D0 to GND ([Seeed's schematic](https://files.seeedstudio.com/products/113010003/Wio-SX1262%20for%20XIAO%20V1.0.pdf)). With the pin in place, a flash has to be about 20 times brighter to be seen, and most will be missed. [Assembly](#assembly-and-mounting) step 2 says how.

| From | To | Needed for |
|---|---|---|
| Battery pack + and − | XIAO BAT+ and BAT− pads | always |
| XIAO D0, soldered on the XIAO itself with its pin cut | 3V3, through 220 kΩ, and GND, through 47 nF | always |
| Light sensor, collector | XIAO D0 | A |
| Light sensor, emitter | GND | A |
| XIAO 3V3, GND | ADS1115 VDD, GND | B |
| XIAO D7, D6 | ADS1115 SCL, SDA | B |
| XIAO 3V3 | Midpoint, through 470 kΩ | B |
| Midpoint | GND, through the other 470 kΩ, with the 10 µF ceramic capacitor beside it | B |
| Midpoint | ADS1115 A3, and one screw of each clamp terminal | B |
| Other screw of clamp 1, 2, 3 | ADS1115 A0, A1, A2, each through 1 kΩ | B |

Cut the 3.5 mm plug off a clamp's lead, so that no metal can be touched outside the case. Before you cut, find the two signal wires with a meter: they go to the plug's tip and sleeve, and measure tens of ohms between them.

Use shielded two-core cable for the light sensor, up to about 2 m, with the shield to GND at the monitor. The radio uses D1 to D5 and D8 to D10. The BAT pads are under the XIAO: solder that lead before the radio board covers them.

## Circuit board

The pictures of the board are [at the top of this page](#solar-monitor).

The board replaces the wiring above. The radio boards are the same bought ones, and the program does not change. The pictures of the radio boards are simplified.

> [!IMPORTANT]
> This board has been designed and checked on a computer only. Nobody has made or tested one. Have someone qualified review it before you order it.

**Try its shape on paper first.** Print the [paper template](hardware/pcb/fabrication/solar_monitor_paper_template.pdf) on A4 at 100 % ("Actual size"), check its rulers, stick it on card, cut it out and lay it in the printed case. It shows the outline, the screw holes and the height, not the circuit.

**Files, in [`hardware/pcb`](hardware/pcb)**

| File | What it is |
|---|---|
| [`solar_monitor_gerbers.zip`](hardware/pcb/fabrication/solar_monitor_gerbers.zip) | What a board maker needs to make the bare board |
| [`solar_monitor_parts_list.csv`](hardware/pcb/fabrication/solar_monitor_parts_list.csv), [`solar_monitor_placement.csv`](hardware/pcb/fabrication/solar_monitor_placement.csv) | For the maker to fit the small parts. The shop's part numbers are left empty: choose and check them |
| [Schematic](hardware/pcb/fabrication/solar_monitor_schematic.pdf), [assembly drawing](hardware/pcb/fabrication/solar_monitor_assembly_drawing.pdf) | To read and to solder by |
| `solar_monitor.kicad_pro` | The KiCad 9 project, to change the board |

**To order:** 2 layers, 1.6 mm thick, lead-free finish, 64.8 × 35.7 mm. Let the board maker fit **U3**, the ADS1115: its legs are only 0.5 mm apart. The other small parts can be soldered by hand.

**Light sensor alone?** Leave out U3, J2, C3, C4 and R3 to R11. **Clamps alone?** Leave J3 empty, but keep R2 and C5.

| Plug | What goes there |
|---|---|
| **BATTERY** (J1) | The lead from the case's contacts. Check + and − with a meter against the marks on the board, because ready-made leads come both ways round |
| **LIGHT** (J3) | The light sensor: collector to **C**, emitter and the cable's shield to **E** |
| **CLAMPS** (J2) | Two screws for each clamp, beside the numbers 1, 2 and 3. Clamps with a 1 V output only, and only on the AC side |

**Putting it together**

1. Solder the small parts, or have the board maker do it, then the battery socket and the terminals.
2. Solder a short stiff wire to each BAT pad under the XIAO, standing straight down. Put the XIAO on with the wires through the two inner holes. Check that they touch nothing else, solder the 14 pins and then the two wires, and cut them short. **The D0 pin is not cut here:** on this board it does not reach the radio board.
3. Solder two 1 × 7 pin rows for the radio board. Plug it on **face down, with its button at the end marked BUTTON**. The wrong way round puts the supply on the wrong pins. Fit the antenna.
4. Before the battery goes anywhere near, check with a meter that BAT+ and GND, 3V3 and GND, and 5V and GND are not joined.
5. Power it from USB only at first, without the battery, and [load the program](#loading-the-firmware).
6. Put the case on the wall with its four screws first, because the board partly covers two of them. Cut the solder points under the terminals to 2.5 mm or less. Screw the board onto its four posts with **M2 × 5 mm** screws, no longer. Then disconnect USB and plug in the battery lead.

## Loading the firmware

The program loads from the Arduino IDE over USB-C, on the table, before any clamp is on a mains wire. **Fit the antenna before you power the radio.**

1. In Preferences, add this board address: `https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json`
2. In Boards Manager, install **Seeed nRF52 Boards**. In Library Manager, install **RadioLib 8.0.0**.
3. Set `CLAMP_AMPS` in [`config.h`](firmware/solar_monitor/config.h): `{30, 0, 0}` for one clamp of 30 A, `{30, 30, 30}` for three, and `{0, 0, 0}` for the light sensor alone.
4. Open `firmware/solar_monitor`, choose **Seeed XIAO nRF52840**, and upload. If the port does not appear, press the reset button twice quickly.
5. **Clamps alone:** open the Serial Monitor with line ending "New Line" and type `set pulses_per_kwh 0`. Otherwise it waits for flashes and shows 0.

**Then give it the key of your home.** Until then it speaks with a key that is published in this repository, so anybody could pose as your sensor. On the receiver's page, open **Add a sensor** and press **Show the line**. With the sensor on USB, open the Serial Monitor, with line ending "New Line", send that line, and close the Serial Monitor again. You can do this now, before you close the case.

The receiver must run a program of 25 December 2026 or later. An older one shows energy today as `value_70`.

## Assembly and mounting

![Inside: battery pack bay in front, clamp board, radio and cable clamp behind](docs/images/inside.png)

**On the table**

1. **Pack.** Solder the cell to the charger board's B+ and B−, one wire at a time, and OUT+ and OUT− to the flat half of the contacts. Fix the cell in the shell with one strip of thin foam tape, so that it has room to swell a little with age. The charger board's socket goes in its opening.
2. **D0 pin.** Only when you wire by hand. Do this before the XIAO and the radio board are joined. D0 is the first pin on the left with the USB socket at the top. Cut it flush with its black strip, so that it cannot enter the radio board. If the strip is not soldered yet, pull that one pin out of it instead. Solder the D0 wire to D0 on the XIAO. **Check it** once the boards are joined, with no battery, no USB and the wire's other end free: a meter must not show about 10 kΩ between D0 and 3V3. If it does, the pin still touches the radio board.
3. **Contacts.** Solder the spring half to the XIAO's BAT+ and BAT− pads, also before the boards are joined. With the circuit board, solder it to the battery lead instead. Check with a meter that plus meets plus, and that the magnets attract. Only then glue the spring half into the case's tower, let the other half find its place on it, and glue that into the pack cover. Close the pack with three pan head screws.
4. **Board.** Solder the small parts to the perforated board, following the [wiring](#wiring). Tape it onto the posts and rests in the case with the terminals toward the cable holes, and tape the radio stack beside it. Take care that neither covers the two wall screw holes at the ends. A [circuit board](#circuit-board) goes on the four posts instead. The antenna lies flat along the wall, away from the cables.
5. **Light sensor.** Put the TEPT5700 into the black head from behind until its collar stops. Solder the cable, cover each leg with heat-shrink, and put a tight cable tie on the cable inside the head. Close it with the cap and a drop of glue.
6. **Cables.** Lead the clamps' cables through holes 1, 2 and 3 and the light sensor's through M. Push a plug into each hole that is left, from outside, until its collar is behind the block. Screw the bar down until the cables cannot be pulled. Cables much thinner than 4 mm need a turn of tape there.
7. **Try everything on the table,** with a torch flashing at the light sensor and the clamps on nothing. Leave the lid off for step 9.

**On the wall**

8. **The monitor goes beside the meter or the distribution box,** never inside it. The case is not rainproof. Use **four screws**: two of 4 mm with a pan head behind the pack, and two countersunk ones of 3.5 mm at the ends of the electronics bay. With the [circuit board](#circuit-board), put the end ones in before it, because it covers part of their heads. In a simulation, two screws alone were too weak for a pull at the lid. With four, the case held about 8 times a 20 N pull at 40 °C. That is an estimate, not a test. Wires often run in the wall just there, so let the electrician choose the place before anybody drills. If the box is outdoors, put the monitor in a bought plastic enclosure rated IP65, not a metal one, which would block the radio.
9. **Light sensor.** Stick the head on the meter's window with a ring of black tape, with its hole over the kWh light. Keep direct sun off it. For three minutes after you put the pack in, the green light on the XIAO copies the meter's light, so you can see that it is well placed. Do this while the sun is shining, or nothing flashes. **Count both for one minute** in that time: the meter's flashes and the green light's. The two numbers must be the same. If the green light misses some or stays dark, move the head, then check the D0 pin again as in step 2. Then close the lid with the four **nylon** screws. It stays closed from here on.

    **Check a whole day too.** Write down the meter's kWh and `energy_kwh` when a report arrives in the morning, and both again in the evening. Both should have grown by the same amount, within about 1%.
10. **Clamp: the electrician's job.** Read [Safety](#safety). It closes around **one** insulated wire, the live wire between the inverter and the first place where anything else is connected. Around both live and neutral it reads nothing. For three phases, clamps 1, 2 and 3 go on L1, L2 and L3. Each must click shut fully.

## Setting it up

1. Set up the [LoRa Receiver](https://github.com/boodskap/lora-receiver) and open its web page. The monitor has its own card there. Give it a name.
2. **Meter flashes per kWh.** Read the number on the front of the solar meter, beside *imp/kWh*, and type it in. It starts at 3200, which may not be yours. If the meter has several lights, use the kWh one, not kVAh or kvarh. For clamps alone it must be 0.
3. **Mains voltage**, for clamps: read it off the inverter's display at midday.
4. **Threshold**, in watts: less than this counts as making nothing. It starts at 100. For clamps, find your own: at night, set it to 0, wait for two reports, and read the power. Then set it to about one and a half times that. If it is too low, "today" never starts again and there is no warning.
5. **Quiet time expected each day**, in minutes: what counts as a night. It starts at 360. Make it longer if you have longer power cuts, but no more than 600.

| Name | Meaning |
|---|---|
| `power_w` | What the panels make, mean since the last report |
| `energy_kwh` | The total, counted up since you started it |
| `energy_today_kwh` | Since this morning. At night, what the day made |
| `alarm` | Nothing was made for 20 hours |
| `sensor_fault` | There is no light sensor set, and no clamp converter answers |
| `power_2_w`, `power_3_w`, `power_4_w` | Clamps 1, 2 and 3. Only with three clamps, or with a clamp beside the light sensor |
| `temperature_c` | Inside the housing |
| `battery_mv`, `battery_low` | Its battery |

The total starts at 0 and not at your meter's reading. With the light sensor, the few flashes that the inverter causes at night are in the total, as they are on the meter, but not in "today".

`sensor_fault` cannot tell that the light sensor has fallen off: that looks like an inverter that has stopped, and gives the alarm after 20 hours.

### Tuning a clamp

Almost every inverter shows the energy that it made today. On a sunny evening, compare that with `energy_today_kwh`, and set

> new clamp power factor = old one × the inverter's kWh ÷ `energy_today_kwh`

It is called a power factor, but takes up all of the clamp's steady error.

## Battery

![The battery pack tipped out of the case](docs/images/pack_out.png)

**To charge it,** press the button at the pack's end and lift that end out. Plug any USB-C cable and phone charger into the pack, on a desk. It should take two to three hours. The light behind its slots is usually red while it charges, and blue or green when it is full. To put it back, slide the two tabs into their slots and press the other end down until it clicks.

**The best time is the evening,** an hour or more after sunset, and back in before you go to bed. Everything is saved by then and nothing is made meanwhile. If the pack is out all night, the monitor misses the night, and the next day is added to the one before. If you take it out by day, it loses that time and up to 4 hours before it. A second pack keeps the gap short.

The pack **cannot be charged in the case**. The case covers its socket on purpose, so that a charger is never joined to electronics whose wires go into a distribution box.

The monitor should draw about 2.3 mAh a day with the home receiver. That is worked out from the parts' datasheets and typical figures for our [power monitor](https://github.com/boodskap/power-monitor), which has the same electronics, and not measured. It assumes that the D0 pin is cut. With what the cell loses by itself, a 1800 mAh pack should last **about a year**. Over LoRaWAN, at a long distance, it is less.

| What | mAh a day, estimated |
|---|---|
| Reports, every 15 minutes | 0.8 |
| Clamps, every 20 seconds. None with the light sensor alone | 0.7 |
| Sleeping, and waiting for flashes | 0.7 |

Below 3.55 V it reports once an hour and says that the battery is low.

## Using a LoRaWAN gateway

You need a LoRaWAN gateway in range and a network server, such as The Things Stack or ChirpStack 4. The firmware is set to India's IN865 band.

1. On the table, connect the XIAO by USB, open the Arduino IDE's Serial Monitor with line ending "New Line", and type `show` to see the DevEUI. Register it as an OTAA device, Class A, LoRaWAN 1.0.4 with regional parameters RP002-1.0.4.
2. Type `appkey`, a space and the 32 digits from the network server, then `link lorawan`. Close the Serial Monitor, and it restarts and joins. Type `help` for all the commands.
3. Paste [`lorawan/payload_formatter.js`](lorawan/payload_formatter.js) into the network server, for uplinks and downlinks. It gives the same names as above.

A monitor that has its keys can be moved later from the receiver's web page. If it cannot join in six tries, it comes back to the receiver by itself. To change a setting from the gateway, send a downlink on port 1:

| JSON, with the formatter | Bytes |
|---|---|
| `{"period_minutes": 30}` | `00 01 90 1C` |
| `{"pulses_per_kwh": 1600}` | `00 12 80 19` |
| `{"mains_volts": 240}` | `00 13 E0 03` |
| `{"threshold": 150}` | `00 07 AC 02` |
| `{"quiet_minutes": 360}` | `00 0E D0 05` |
| `{"link": "receiver"}` | `02` |

The sensor keeps within 30 seconds of sending a day, which is The Things Network's fair use limit. On a slow link it therefore reports less often, and leaves out the last numbers of the table if they do not fit.

## Limits and cautions

- **Plain grid-tied inverters only.** A clamp cannot tell which way the power flows. On an inverter with a battery, charging from the mains would count as sun. The light on a two-way meter has the same trouble.
- **Micro-inverters** work if their joint AC cable passes the clamp or the solar meter.
- **Small systems.** Below about 500 W of panels, lower the threshold, or most of a dull day is lost.
- **It says that the inverter has stopped, not why,** and only about 20 hours later. Dirt, shade or one bad panel shows only as less energy than on other sunny days.
- **Range** has not been measured. A metal box blocks radio, so keep the monitor outside it.
- **Heat.** Do not mount it in direct sun or above the inverter. The cell must not be charged above 45 °C.
- **Battery.** Do not use a swollen, dented or unprotected cell. Charge the pack where you can see it, on a hard surface, at room temperature, with its slots open. Its contacts are live, so do not carry it loose with keys or coins. If it bulges or its cover no longer sits flat, stop using it.
- **USB-C to USB-C cables** do not work with some of these charger boards. A USB-A to USB-C cable does. For both, choose a board with two 5.1 kΩ resistors at its socket.
- **Do not carry or hang the monitor by its pack.** The latch is worked out for a pull of up to 20 N (2 kg), at 40 °C, on our shared housing, which has the same latch. Nobody has pulled on a printed one yet.
- **Printed plastic burns.** PETG and ASA are not flame-retardant, which is one more reason to keep the monitor out of the distribution box.
- **Privacy.** Reports to the home receiver are signed, so they cannot be forged without your key, but anybody in range can read them. LoRaWAN encrypts them.
- **Radio rules.** The home link uses 865.4 MHz, in India's licence-exempt 865 to 868 MHz band. Other countries have other rules.

## Packaging

![The open box from above, with the rooftop solar monitor and its parts in their thermocol pockets](docs/images/packaging_open.png)

A snug cardboard box, 230 x 220 x 75 mm inside, with pockets cut from flat thermocol (EPS) sheets. [`packaging`](packaging) has the cutting files, full-size paper patterns and a packing guide, with notes on sending the battery. It is a design: nothing has been cut or drop-tested yet.

## To make this a product

**Not tested yet:** everything that needs hardware. Start with these.

1. The light sensor on several makes of solar meter, by day and night, with the count compared to the meter's display over a week.
2. The clamp's estimate against a reference power meter, from sunrise to sunset, on several inverters, and what each inverter draws at night.
3. The new-day rule through real clouds, power cuts and the monsoon.
4. The battery's life, the range, the fit of the snap-out pack after many uses, and the heat in the case in summer.

**Worth improving**

- Measure the voltage too, with an isolated and certified metering part, so that the power is real power and its direction is known. That also opens the way to inverters with batteries.
- Read the inverter's own numbers over its RS485 port (Modbus), where it has one.
- Send the time from the receiver, so that a day is a calendar day.
- One circuit board with its own certified radio module, in place of the [carrier board](#circuit-board) with bought radio boards. A moulded, flame-retardant, rainproof case.
- Clamps with double-insulated leads that are rated for the voltage in the box.

**Standards and approvals to look at.** This is a starting list, not legal advice. Ask a test laboratory which apply.

- Electrical safety: IEC 61010-1, and IEC 61010-2-032 for current clamps.
- Battery: IS 16046 (IEC 62133) and BIS registration, and UN 38.3 for transport.
- Radio: equipment type approval from India's WPC for the 865 to 868 MHz band.
- Solar installations: IEC 62548 for the panels' side, IEC 61724-1 for monitoring, and your state's metering rules.
- Case: UL 94 V-0 for the plastic, and IEC 60529 for the IP rating.

## In this repository

| Folder | What is in it |
|---|---|
| [`firmware/solar_monitor`](firmware/solar_monitor) | The program. `solar_monitor.ino`, `clamps.h`, `meter_light.h` and `power_math.h` are about solar power. `sensor_node.h` and `sensor_link.h` are shared with our other sensors and come from the [receiver's repository](https://github.com/boodskap/lora-receiver) |
| [`lorawan`](lorawan) | Payload formatter for The Things Stack and ChirpStack |
| [`hardware`](hardware) | STL, 3MF and STEP files, and the source of the 3D design |
| [`hardware/pcb`](hardware/pcb) | The circuit board: KiCad project, files for the board maker, and `board.py`, which our shared tool turns into the project |
| [`docs`](docs) | Wiring diagram and pictures |
| [`tests`](tests) | Checks that need no hardware: `tests/run.sh` |
| [`packaging`](packaging) | Cardboard box and thermocol insert: cutting files, paper patterns and the packing guide |

## License

[MIT](LICENSE). The program uses [RadioLib](https://github.com/jgromes/RadioLib), which has the MIT license too.
