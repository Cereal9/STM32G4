# Robot car build tracker (snapshot)

Snapshot of the "Robot car build tracker" Claude Sheet, revision 20, taken 2026-12-07.
The live Sheet is the source of truth: https://claude.ai/artifact/2x1o2HPCGyFkTxrYjYgjmE

## Budget

| | Estimate |
| --- | --- |
| Phase 0 | $119 |
| Phase 1 | $922 |
| Phase 2 | $398 |
| Spent so far | $0 |

## Parts

| Item | Phase | Status | Qty | Est. each | Est. total | Where to buy | Notes |
| --- | --- | --- | --- | --- | --- | --- | --- |
| NUCLEO-G474RE | 0 | To order | 1 | $21 | $21 | Newark (authorized ST distributor): mfr part NUCLEO-G474RE. Backup: NUCLEO-G491RE | Main controller, the same STM32G474 chip planned for the custom PCB. Docs: RM0440, UM2505, STM32G474RE datasheet |
| B-G431B-ESC1 | 0 | To order | 1 | $40 | $40 | [DigiKey](https://www.digikey.com/en/products/detail/stmicroelectronics/B-G431B-ESC1/10321670), [ST eStore](https://estore.st.com/en/products/evaluation-tools/product-evaluation-tools/mcu-mpu-eval-tools/stm32-mcu-mpu-eval-tools/stm32-discovery-kits/b-g431b-esc1.html) | Bench board for writing your own FOC |
| DFRobot 2804 gimbal motor with built-in AS5600 encoder (FIT1034) | 0 | To order | 1 | $19 | $19 | [DigiKey 1738-FIT1034-ND](https://www.digikey.com/en/products/detail/dfrobot/FIT1034/28531127), [DFRobot](https://www.dfrobot.com/product-3005.html) | Encoder included. Upgrade: iPower GM2804 with AS5048A (14-bit SPI) from RobotShop, about $48 |
| Adafruit CAN Pal transceiver, TJA1051T/3 (product 5708) | 0 | To order | 3 | $4 | $12 | [DigiKey 1528-5708-ND](https://www.digikey.com/en/products/detail/adafruit-industries-llc/5708/18716420) | Replaces the SN65HVD230 boards. 3.3V logic, CAN FD capable. Header comes loose, solder it on |
| Adjustable bench power supply (30V 5A, current limit) | 0 | Arrived | 1 | $0 | $0 | [Newegg (Hyelec 30V 5A)](https://www.newegg.com/p/30N-0173-00068) | Already have one. Set the current limit low for every first power-up |
| USB logic analyzer, 24MHz 8-channel | 0 | To order | 1 | $27 | $27 | [DigiKey 1568-18627-ND](https://www.digikey.com/en/products/detail/sparkfun-electronics/18627/15842546), [SparkFun](https://www.sparkfun.com/usb-logic-analyzer-24mhz-8-channel.html) | Works with PulseView on Ubuntu. Decodes CAN, SPI, I2C |
| ODrive S1 | 1 | To order | 2 | $149 | $298 | [ODrive shop](https://shop.odriverobotics.com/products/odrive-s1) | One per wheel, talks CAN. Comes with a 2 ohm 50W brake resistor |
| G30-style 10 in rear hub motor wheel, 36V 500W, tubeless tire | 1 | To order | 2 | $130 | $260 | [Walmart](https://www.walmart.com/ip/60-70-6-5-Motor-Electric-Scooter-36V-500W-Engine-Wheel-for-Max-G30-Scooter-Rear-Driving-Wheel-Tire-Motor-Parts/5302058793). Alternates: [Monster Scooter Parts](https://monsterscooterparts.com/products/hub-motor-tubeless-pneumatic-rear-wheel-assembly-for-the-ninebot-g30-max-scooter-missing-hardware), [Shopabunda 350W](https://www.shopabunda.com/products/electric-scooter-hub-motor-with-inflatable-tire-10-inch-350w-rear-wheel-brushless-hub-motor-kit-waterproof-scooter-wheel-motor-conversion-kit-for-ninebot-max-g30-electric-scooter) | Confirm hall sensor cable with seller. Missing hardware doesn't matter, we make our own mounts |
| 36V 20Ah Li-ion e-bike battery, 30A BMS, with charger | 1 | To order | 1 | $200 | $200 | [Walmart (LGECOLFP)](https://www.walmart.com/ip/5694304708) | Price is an estimate. XT60 plug, so add an XT60 to XT90 adapter or rewire |
| Heat spreader plate for ODrive S1 | 1 | To order | 2 | $12 | $24 | [ODrive shop](https://shop.odriverobotics.com/products/heat-spreader-plate-for-odrive-s1) | Needed for the full 40A rating |
| Main fuse and holder (MIDI or ANL) | 1 | To order | 1 | $20 | $20 | Amazon: "MIDI fuse holder 40A" | Pick the rating once motors are chosen. Mount near the battery |
| E-stop mushroom button, twist to release | 1 | To order | 1 | $15 | $15 | Amazon: "emergency stop button 22mm twist release" | Drives the contactor coil |
| DC contactor, 100A, contacts rated 48V or higher, 12V coil | 1 | To order | 1 | $35 | $35 | Amazon: "100A DC contactor 12V coil" | Budget pick. Fallback: [ATO 100A](https://www.ato.com/100a-dc-contactor-single-pole-12v-24v-48v) at about $104 |
| 10 AWG silicone wire (red and black) and XT90 connectors | 1 | To order | 1 | $35 | $35 | Amazon | Battery and motor bus wiring |
| USB isolator | 1 | To order | 1 | $25 | $25 | Amazon: "USB isolator ADuM3160" | Protects your laptop USB while tuning ODrives |
| 36V to 12V buck converter, small (for contactor coil) | 1 | To order | 1 | $10 | $10 | Amazon: "36V to 12V buck converter 3A" | Powers the contactor coil through the e-stop |
| 2040 aluminum extrusion, 1000 mm (5-pack) | 2 | To order | 1 | $43 | $43 | [Home Depot (SKYSHALO 5-pack)](https://www.homedepot.com/p/SKYSHALO-5-Pieces-39-4-in-T-Slot-2040-Aluminum-Extrusion-Profile-European-Standard-Anodized-Linear-Rail-High-Strength-Extruded-2040OBLXCDG59PS29001V0-S403/335665044) | Two 36 in side rails plus three cross members |
| Corner brackets, T-nuts, M5 bolts kit | 2 | To order | 1 | $30 | $30 | Amazon: "2040 corner bracket T-nut M5 kit" | Get extra T-nuts |
| 6061 aluminum plate, 1/4 in, 12 x 12 in | 2 | To order | 1 | $40 | $40 | Online Metals or McMaster-Carr | Rear axle dropout plates and the wiper motor crank arm. Measure the axle before cutting |
| Go-kart spindle and bracket set, 5/8 in, left and right | 2 | To order | 1 | $40 | $40 | [eBay 4.5 in x 5/8 in kit](https://ebay.com/itm/176288291483), or Azusa from a kart shop | Front steering knuckles |
| Go-kart tie rods with rod ends (heim joints), plus one drag link | 2 | To order | 1 | $30 | $30 | Amazon or eBay: "go kart tie rod 5/16 heim joint" | Rod ends with lock nuts, no slop |
| Front wheels, 8 to 10 in pneumatic, 5/8 in bearings | 2 | To order | 2 | $30 | $60 | Amazon, eBay, or Harbor Freight | Match the bearing bore to the spindle axle |
| Steel plate, 1/4 in, about 6 x 24 in (front steering plate) | 2 | To order | 1 | $25 | $25 | Local metal supplier, Online Metals, or McMaster-Carr | Carries the kingpin brackets |
| 12V windshield wiper motor | 2 | To order | 1 | $25 | $25 | Junkyard, eBay, or Amazon | Worm gear holds the steering angle. Rewire to run both directions |
| BTS7960 43A H-bridge module (2-pack) | 2 | To order | 1 | $14 | $14 | [Walmart 2-pack](https://www.walmart.com/ip/2Pcs-BTS7960-43A-High-Power-Motor-Driver-Module-Smart-Car-Driver-Module-for-Current-Limit/8983063581) | 6 to 27V input, so it runs from the 12V buck. Spare included |
| 36V to 12V buck converter, 10A (steering power) | 2 | To order | 1 | $15 | $15 | Amazon | Powers the wiper motor through the BTS7960 |
| AS5600 magnetic encoder breakout and magnet | 2 | To order | 1 | $6 | $6 | Amazon | Reads the steering angle on the wiper motor output shaft |
| HDPE sheet, 1/4 in, 24 x 36 in | 2 | To order | 1 | $50 | $50 | Amazon or US Plastics | Deck that everything mounts to |
| PETG filament | 2 | To order | 1 | $20 | $20 | Amazon | Brackets and mounts. PLA softens in summer sun |
| 36V to 5V 5A buck converter | 3 | Later | 1 | $20 | $20 | Amazon | Powers the Pi 5. Stays on after an e-stop |
| Pi Camera Module 3 | 4 | Later | 1 | $25 | $25 | Raspberry Pi resellers | Live video |
| INA228 breakout and external shunt | 5 | Later | 1 | $25 | $25 | Adafruit, DigiKey | Prototype before the custom power board |
| Smart BMS with UART (JBD or Daly) | 5 | Later | 1 | $40 | $40 | Amazon | Only if your battery's BMS can't report cell voltages |
| RPLIDAR C1 | 7 | Later | 1 | $70 | $70 | DFRobot, Waveshare | Supports ROS 2 |
| Jetson Orin Nano Super Developer Kit | 7 | Later | 1 | $249 | $249 | SparkFun, NVIDIA resellers | GPU vision for autonomy |
| IMU breakout (BNO085 or ICM-42688) | 7 | Later | 1 | $25 | $25 | Adafruit, SparkFun | Heading and tilt |

## Build plan

| Done | Phase | Step | Needs | Test to pass |
| --- | --- | --- | --- | --- |
| [ ] | 0 | Flash the Nucleo-G474RE: blink an LED, then printf over UART | NUCLEO-G474RE | Prints over USB serial |
| [ ] | 0 | Spin the gimbal motor with ST's Motor Control Workbench | B-G431B-ESC1, gimbal motor, bench supply | Motor runs smooth on ST's firmware |
| [ ] | 0 | Write your own FOC: open loop, then current sensing, then closed loop | B-G431B-ESC1, gimbal motor | Holds speed when you load it lightly by hand |
| [ ] | 0 | Bring up FDCAN between the Nucleo and the ESC1 | Nucleo, ESC1, CAN transceivers | Speed commands go over CAN and the motor follows |
| [ ] | 1 | Calibrate each ODrive with its hub motor on the bench, wheels off the ground | ODrives, hub motors, bench supply, USB isolator | Both wheels spin in velocity mode from the ODrive GUI |
| [ ] | 1 | Wire battery, fuse, e-stop, contactor and motor bus | Battery, fuse, e-stop, contactor, wire, XT90s | E-stop cuts motor power every time you press it |
| [ ] | 1 | Nucleo drives both ODrives over CAN with a watchdog | Nucleo, ODrives, CAN transceiver | Wheels stop within 200 ms when commands stop |
| [ ] | 2 | Cut and assemble the frame, check that it's square | Extrusion, brackets, T-nuts | Both diagonals measure the same |
| [ ] | 2 | Make axle dropout plates and mount the rear hub motors | Aluminum plate, hub motors | Wheels spin true and the frame sits level |
| [ ] | 2 | Build the front steering: steel plate, kingpin brackets, spindles, tie rod and end stops | Steel plate, spindle kit, tie rods, front wheels | Steers lock to lock with no binding or slop, toe close to zero |
| [ ] | 2 | Wiper motor servo: rewire for two directions, add the AS5600, position PID on the Nucleo | Wiper motor, BTS7960, 12V buck, AS5600, Nucleo | Holds the commanded angle within 1 to 2 degrees, stops at soft limits, centers if commands stop |
| [ ] | 2 | Electronic differential: slow the inner rear wheel based on steering angle | Nucleo, ODrives | No tire scrub or hop in a full-lock turn |
| [ ] | 2 | Mount the deck, battery and electronics | HDPE sheet, PETG mounts | Nothing moves when you shake the robot |
| [ ] | 2 | First drive on concrete, with a tethered gamepad | Everything above | Drives straight, turns smoothly at full lock, e-stop works while moving |
| [ ] | 2 | First drive on grass | Everything above | Climbs a mild slope without stalling or overheating |
| [ ] | 3 | Pi 5 with gamepad and web control | Pi 5, buck converter | Stops by itself when WiFi drops |
| [ ] | 4 | Live video on the dashboard | Pi Camera Module 3 | You can drive using only the video |
| [ ] | 5 | Design and build the power board PCB | INA228, CAN transceiver, KiCad, JLCPCB | Live voltage and current on the dashboard |
| [ ] | 6 | Arty A7 CAN to UDP telemetry bridge | Arty A7, CAN transceiver, Ethernet cable | PC receives timestamped telemetry from the FPGA |
| [ ] | 7 | Autonomy with ROS 2 | Jetson, RPLIDAR C1, IMU | Maps a room and avoids obstacles |
