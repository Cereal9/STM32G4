# Build steps

Exported from the CAD model's Build it tab. The model is the source of truth: re-export this file when it changes.

## Raw stock and supplies

| Qty | Item | Notes |
| --- | --- | --- |
| 5 | 2040 T-slot aluminum extrusion, 1000 mm | 20 series with a 6 mm slot. Sold as a 5-pack. |
| 2 | 6061-T6 aluminum plate, 1/4 in, 12 x 24 in | The front plate needs the full 24 in length. |
| 1 | 6061-T6 aluminum plate, 1/2 in, 12 x 12 in | Slow to saw by hand. A shop can waterjet the two drop plates from the file instead. |
| 1 | 6061-T6 aluminum angle, 2 x 1-1/2 x 1/4 in, 2 ft |  |
| 1 | Steel flat bar, 1/4 x 1-1/4 in, 5 ft | The braces are cut long, bent, then trimmed. |
| 1 | HDPE sheet, 1/4 in, 24 x 36 in |  |
| 2 | 6061-T6 aluminum sheet, 1/8 in, 12 x 24 in |  |
| 1 | 6061-T6 aluminum angle, 1-1/2 x 1-1/2 x 1/8 in, 4 ft |  |
| 1 | 6061-T6 aluminum bar, 1-1/2 x 1-1/2 in, 6 in |  |
|  | PETG filament | PLA softens in a hot car or summer sun. |
|  | 10 AWG silicone wire, red and black, and XT90 connectors | Battery, fuse, contactor and motor drives. The runs are short, so 2 m of each color leaves spare. |
|  | Branch fuses and holders, 58 V DC or more, and a precharge resistor | One fuse for each converter feed and one for steering. Have the precharge circuit checked by someone who knows it. |
|  | 22 to 16 AWG silicone wire, ferrules, ring terminals, heat shrink and cable ties | Signals, 5V and 12V, and the two feeds to the front. |
|  | Two 120 ohm resistors | One across each end of the CAN bus, unless the board there has its own. |
|  | Thermal paste | Between each ODrive, its spreader and the plate. |
|  | Raspberry Pi 5 camera cable, 22-pin to 15-pin, 300 mm | The plain cable in the camera's box may not fit a Pi 5. Get the camera cable, not the display one. |
|  | Thin foam tape | Pads the battery inside its rails. |
|  | Blue threadlocker | For every bolt with no lock nut. |
|  | Metal primer and enamel spray paint | One can of each, for the steel braces. |
|  | Cutting oil |  |

## Bought parts and fasteners

| Qty | Part | Spec |
| --- | --- | --- |
| 1 | 36V to 12V buck converter, 10 A | 36V to 12V, 10 A, potted case |
| 1 | 36V to 12V buck converter, 3 A | 36V to 12V, 3 A, for the contactor coil |
| 1 | 36V to 5V buck converter, 5 A | 36V to 5V, 5 A or more |
| 2 | Axle spacer | 5/8 in bore steel spacer x 21/32 in |
| 2 | Battery hold-down strap, 1 in | 1 in cam-buckle or hook-and-loop strap |
| 1 | Battery, 36V 20Ah | 36V 20Ah Li-ion pack, 30 A BMS, with charger |
| 2 | Brake resistor, 2 ohm 50 W | 2 ohm 50 W, comes with each ODrive S1 |
| 1 | CAN transceiver (CAN Pal) | Adafruit 5708, TJA1051T/3 |
| 22 | Corner bracket (20 series) | 2020-series cast corner bracket, from the 20-set kit |
| 1 | Current sensor (INA228 and shunt) | INA228 breakout with external shunt, phase 5 |
| 1 | Drag link with rod ends | 5/16-24 link, 130 mm between joint centers |
| 1 | E-stop button in its box | 22 mm twist-release mushroom e-stop with enclosure |
| 2 | Front spindle (5/8 in x 4-1/2 in axle) | Go-kart spindle, 5/8 in axle, 4-1/2 in long, right and left |
| 2 | Front wheel (4.10/3.50-4, 5/8 in bearings) | 4.10/3.50-4 pneumatic wheel, 5/8 in bearings, 2.2 in offset hub |
| 2 | Hex bolt | Grade 5 hex bolt, 1/2 in x 3-3/4 in |
| 2 | Hex bolt | Grade 5 hex bolt, 3/8 in x 1-1/2 in |
| 2 | Hex bolt | Grade 5 hex bolt, 3/8 in x 1-1/4 in |
| 19 | Hex bolt | Grade 5 hex bolt, 5/16 in x 1 in |
| 3 | Hex bolt | Grade 5 hex bolt, 5/16 in x 1-1/4 in |
| 4 | Hex bolt | Grade 5 hex bolt, 5/16 in x 3-1/2 in |
| 2 | Hub motor axle (fixed, with flats) | Part of the hub motor |
| 4 | Hub motor axle nut | M12 nut, same thread as your motor axle |
| 2 | Kingpin bracket (from the spindle set) | From the go-kart spindle set, drilled for two 3/8 in bolts |
| 99 | M5 T-nut | M5 T-nut, 20 series, 6 mm slot |
| 19 | M5 button-head bolt | ISO 7380 M5 x 12 |
| 2 | M5 button-head bolt | ISO 7380 M5 x 14 |
| 34 | M5 button-head bolt | ISO 7380 M5 x 18 |
| 18 | M5 button-head bolt | ISO 7380 M5 x 25 |
| 4 | M5 button-head bolt | ISO 7380 M5 x 45 |
| 44 | M5 button-head bolt | ISO 7380 M5 x 8 |
| 18 | M5 nylon lock nut | M5 nylon-insert lock nut |
| 2 | Machine screw | M2 x 5 button-head screw |
| 4 | Machine screw | M2 x 6 button-head screw |
| 6 | Machine screw | M2.5 x 6 button-head screw |
| 4 | Machine screw | M3 x 10 button-head screw |
| 2 | Machine screw | M3 x 12 button-head screw |
| 2 | Machine screw | M3 x 14 button-head screw |
| 4 | Machine screw | M3 x 25 button-head screw |
| 16 | Machine screw | M3 x 6 button-head screw |
| 22 | Machine screw | M3 x 8 button-head screw |
| 9 | Machine screw | M4 x 10 button-head screw |
| 4 | Machine screw | M4 x 16 button-head screw |
| 3 | Machine screw | M6 x 16 button-head screw |
| 1 | Main contactor, 100 A, 12V coil | 100 A DC contactor, contacts rated 48V or more, 12V coil |
| 1 | Main fuse and holder (MIDI) | MIDI fuse holder with cover, 58 V DC or more, fuse sized to the battery wire |
| 4 | Motor post | Aluminum spacer, 5/16 in bore x 2-5/8 in |
| 1 | NUCLEO-G474RE |  |
| 2 | Nylon lock nut | Nylon-insert lock nut, 1/2 in |
| 1 | Crank nut | M10 nylon-insert lock nut, match the motor shaft |
| 4 | Nylon lock nut | Nylon-insert lock nut, 3/8 in |
| 25 | Nylon lock nut | Nylon-insert lock nut, 5/16 in |
| 2 | Nylon lock nut | Nylon-insert lock nut, 5/8 in |
| 18 | Nylon spacer under the electronics plate | Nylon spacer, M5 x 6 |
| 2 | ODrive S1 heat spreader plate | Heat spreader plate for ODrive S1 |
| 2 | ODrive S1 motor controller | ODrive S1 |
| 1 | Pi Camera Module 3 | Raspberry Pi Camera Module 3 |
| 1 | Raspberry Pi 5 | Raspberry Pi 5 with active cooler |
| 2 | Rear hub motor wheel (36 V 350 W, 10 in) | G30-style 36 V 350 W hub motor wheel, 60/70-6.5 tire |
| 3 | Rubber grommet | Rubber grommet for a 1-1/8 in hole in 1/4 in panel, about 3/4 in bore |
| 9 | Screw-down cable tie mount | Nylon cable tie mount, one M4 or No. 8 screw, about 18 x 11 mm |
| 1 | Sensor magnet | 8 x 2.5 mm magnet, comes with the AS5600 board |
| 1 | Steering angle sensor (AS5600) | AS5600 magnetic encoder board |
| 1 | Steering motor (12V wiper motor) | 12V windshield wiper motor, rewired to run both ways |
| 1 | Steering motor driver (BTS7960) | BTS7960 43 A H-bridge module |
| 6 | Threaded standoff | M2.5 male-female hex standoff, 10 tall, 5 stud |
| 12 | Threaded standoff | M3 male-female hex standoff, 10 tall, 5 stud |
| 1 | Tie rod with rod ends | 5/16-24 tie rod, 24-15/32 in between joint centers |
| 4 | Washer | Flat washer, 12.5 bore x 24 x 2.5 |
| 2 | Washer | Flat washer, 16.2 bore x 30 x 2.4 |
| 44 | Washer | Flat washer, 5.3 bore x 15 x 1.2 |
| 2 | Washer | Flat washer, 8.4 bore x 13 x 1.59 |
| 3 | Washer | Flat washer, 8.4 bore x 24 x 1.59 |

## Tools

- Tape measure, ruler and square
- Center punch and hammer
- Hacksaw with an 18 or 24 tooth blade
- Jigsaw with a metal blade
- Drill and clamps, plus a drill press if you can use one
- Drill bits: 1/8 in, 5.5 mm, 7 mm, 10 mm, 11/32 in, 13/32 in
- Bench vise
- Flat file and round file
- Calipers
- 3 mm hex key
- 1/2, 9/16, 3/4 and 15/16 in wrenches, two each of the first three
- 18 mm wrench for the motor axle
- Safety glasses
- M3, M2.5 and M5 taps with 2.5, 2.1 and 4.2 mm drill bits, and a tap handle
- 5/16-24 tap with its 6.9 mm drill bit
- 2 mm and 1.5 mm hex keys, small nut drivers
- 1-1/8 in hole saw or step bit, 24 mm step bit, 1/2 in and 5/8 in or 16.5 mm bits
- Wire stripper, crimper and soldering iron
- Multimeter

## Before you cut

1. **Measure your motor**
   - Do this before you cut any aluminum plate or drill the brace holes.
   - Measure shoulder to shoulder along the axle, the full axle length, its diameter, and across its flats.
   - Type those sizes into the model, so the plates below match your motor.
   - Also measure how far the motor cover sits inside the axle shoulder. The brace bolt head needs about 1/4 in there, plus room to spin.
   - See where the cable comes out, and whether its plug fits the axle hole.
2. **Measure the spindle set and front wheel**
   - Check the bracket height, the kingpin size and the hub length against the model.
   - The tie rod and wheel spacers depend on them, so buy those two last.
3. **Lay the real modules on the plate**
   - Most hole spacings here are typical ones, not measured.
   - Set each module you bought on the template and move any hole that's off before you drill.

## Make the parts

1. **Mark the brace holes**
   - Mark along the middle of the bottom slot. Punch each spot.
2. **Drill through the rear cross member**
   - Use a 5.5 mm bit, straight through both slots.
3. **Mark the rear plates**
   - Mark the outline and every hole. Make the left and right pairs alike.
4. **Saw the rear plates to shape**
   - Stay just outside the line, then file to it.
5. **Drill the bolt holes**
   - Center punch each hole, then drill 1/8 in first.
   - 5.5 mm for the rail bolts, 11/32 in for the rest.
6. **Drill and file the axle hole**
   - Drill 10 mm, then file only the two ends out until the motor axle slides in.
   - Stop often and try the axle. It should not turn in the hole.
   - Keep each plate with the wheel it was fitted to.
7. **Mark and drill the bridges**
   - Center punch each hole, then drill 1/8 in first.
   - Then use the 11/32 in bit.
8. **Mark the angles**
   - Use the drilled plates as a pattern where the holes match, so they line up.
9. **Drill the angles**
   - 5.5 mm for the rail bolts, 11/32 in for the rest.
10. **Mark the front drop plates**
   - Lay your real kingpin bracket on the plate and check the two large holes before you punch them.
11. **Saw and file the drop plates**
   - The cut-away back edge gives the steering arm room, so don't leave it oversize.
12. **Drill the drop plates**
   - Center punch each hole, then drill 1/8 in first.
   - 5.5 mm for the rail bolts, 13/32 in for the bracket.
13. **Bend the braces**
   - Clamp the bar at the line and hammer close to the vise jaw.
   - Front braces: about 34 degrees at the plate end, 56 at the top.
   - Rear braces: about 51 degrees at the plate end, 39 at the top.
   - Both bends go opposite ways, so the two ends sit at a right angle. Check with a square.
14. **Trim the braces to length**
   - Hold each brace against its drawing and cut off the spare ends.
15. **Mark and drill the braces**
   - Center punch each hole, then drill 1/8 in first.
   - Front: 13/32 in at the plate end, 11/32 in at the top.
   - Rear: 11/32 in at the plate end, 5.5 mm at the top.
16. **Prime and paint the braces**
   - Wipe off the oil first. Keep paint out of the holes.
17. **Mark the front plate**
   - Mark all the holes and the four round corners.
18. **Saw off the corners and file them**
   - Small corner cuts, then round them with the file.
19. **Drill the front plate**
   - Center punch each hole, then drill 1/8 in first.
   - 5.5 mm for the rail bolts, 11/32 in for the four brace holes.
20. **Mark the deck**
   - Mark every hole from the template and round the corners.
21. **Round the corners and drill the deck**
   - 7 mm for the bolts into the frame. They're oversize on purpose, because HDPE grows and shrinks with heat.
   - 6 mm for the electronics plates and mast, 4.5 mm for the e-stop, 1/8 in for the tie mounts.
   - Use the 1-1/8 in hole saw for the three cable holes.
22. **Mark the front electronics plate**
   - Tape the printed template down and punch through each hole center.
23. **Drill the front electronics plate**
   - 2.5 mm for the M3 holes and 2.1 mm for the M2.5 ones.
   - 5.5 mm for the six deck bolts.
24. **Tap the small holes**
   - A drop of oil, half a turn in, a quarter turn back.
   - Wipe off every chip. Loose metal shorts boards.
25. **Mark the drive and power plates**
   - Tape the printed template down and punch through each hole center.
26. **Drill the drive and power plates**
   - 2.5 mm for the M3 holes, 5.5 mm for the four deck bolts.
27. **Tap the small holes**
   - A drop of oil, half a turn in, a quarter turn back.
   - Wipe off every chip. Loose metal shorts boards.
28. **Mark and drill the battery tray**
   - Check your pack's real size first.
29. **Mark and drill the side rails**
   - 5.5 mm holes. Make one left and one right: the strap slots are the same.
30. **Cut the strap slots**
   - Drill a row of 4.5 mm holes, then file them into one slot.
   - Round the slot edges so they can't cut the strap.
31. **Mark and drill the end stops**
   - 5.5 mm holes.
32. **Mark the steering motor plate**
   - Mark the shaft hole and three motor screws from your real motor.
33. **Drill and shape the motor plate**
   - 6.6 mm for the motor, 11/32 in at the corners, 24 mm for the shaft.
34. **Tap the two sensor holes**
   - M3.
35. **Mark and saw the crank**
   - Hole to hole should match your spindle arms, about 4 in.
36. **Drill the crank**
   - If your motor's shaft is a splined taper, a plain round hole won't grip it. Bolt this crank to the motor's own steel arm hub instead.
37. **Drill the block for the tie rod**
   - The long hole is 16.7 mm. Drill it in stages, from both ends.
38. **Drill and tap the block**
   - 5/16-24 on top, 14.5 mm deep. Two M5 holes underneath.
39. **Tap the mast's end holes**
   - M5, about 12 mm deep, in one end only.

## Assemble

1. **Slide T-nuts into the cross members**
   - Rear one: eight in the top slot. Middle one: four in the top slot.
   - Front one: three in the bottom slot and two in the top.
   - You can't add these once the rails are on.
2. **Slide the corner brackets into place**
   - First bolt two T-nuts to each bracket, only two turns.
   - Slide one nut into the end slot and leave the other facing out, ready for the rail.
   - Keep each bracket flush with the end and snug that one bolt.
3. **Slide the rails over the nuts**
   - Stand the cross members in order: front, middle, rear.
   - The front bracket nuts go in first as each rail slides back.
4. **Set the spacing and square the frame**
   - Front member flush with the rail ends. Set the others from the drawing.
   - Measure both diagonals and push until they match, then tighten every bracket.
5. **Turn the frame over and add nuts**
   - Rest it upside down on two 2x4s, so the wheels go on facing up.
   - Slide three T-nuts into the bottom slot of each rail, from the front.
6. **Bolt on the front plate**
   - Threadlocker on all nine bolts. Start them all before you tighten any.
7. **Hang the front drop plates**
   - Slide six T-nuts into the outside slots of each rail first.
   - Threadlocker on the bolts, then tighten.
8. **Bolt on the kingpin brackets and braces**
   - Drill two 13/32 in holes in each bought bracket, using the drop plate as the guide.
   - Fit the upper bolt and nut before the brace, which covers them.
   - The lower bolt also goes through the brace. Then tighten everything.
9. **Fit the spindles**
   - Steering arms point to the rear and inward. Grease the kingpin.
   - Tighten the lock nut until there is no play, but the spindle still swings freely.
10. **Bolt the steering motor to its plate**
   - Check that the shaft sits in the middle of the big hole.
11. **Hang the motor under the front plate**
   - A spacer goes on each long bolt between the two plates.
   - Tighten the four lock nuts evenly.
12. **Fit the crank**
   - Point the front wheels straight ahead and run the motor to the middle of its travel first.
   - The crank points straight back.
13. **Connect the tie rod**
   - Unscrew one rod end, slide the block on, then screw the end back.
   - Set the rod to 24.47 in between ball centers, with both ends screwed in equally.
   - The washer goes between the ball and the arm.
14. **Put on the front wheels**
   - Long side of the hub faces in. Trim or shim the spacer to suit your wheel.
   - If your spindles came with a cotter pin or other nut, use that instead.
   - Leave just enough slack to spin freely, with no wobble.
15. **Swing the steering side to side**
   - Turn it fully both ways by hand. No tire or arm should rub before the stop.
   - Then adjust the rod so the tires are parallel, or up to 1/8 in closer at the front. Tighten the jam nuts.
16. **Link the crank to the tie rod**
   - Washers go above and below each rod end.
   - Slide the block until the link sits level and straight, then tighten its two screws against the rod's flats.
   - Put threadlocker on the bolt that goes into the block.
17. **Mount the angle sensor**
   - Glue the magnet to the middle of the shaft end.
   - The chip should sit about 1 mm below it, so shim the board if it's further.
18. **Hang the rear inner plates**
   - Slide seven T-nuts into the outside slots of each rail, from the back.
   - The seven bolts go through the angle and the plate. Use threadlocker.
19. **Fit the rear braces**
   - The long bolts go through the cross member into the nuts you loaded first.
   - Line those nuts up with a thin pick.
20. **Bolt the bridges to the inner angles**
   - Do this before the motors go in, while you can still reach the nuts.
   - Reach the bolt heads from below, past the 2x4s.
21. **Set the hub motors in**
   - Put the cable side facing the frame if you can. Feed the cable through the hole first.
   - If the small plug won't fit, note the wire colors and push its pins out.
   - The axle flats should drop into the hole without force.
22. **Add the outer plates**
   - Bolt the angle to the plate first, loosely, then slide the plate onto the axle.
   - Bolt the angle to the bridge. Check that the plates are parallel and the wheel turns freely, then tighten.
23. **Tighten the axle nuts**
   - Tighten the two nuts evenly, a little at a time.
   - Then hold a plate and twist the axle end. It should not move at all.
   - Turn the wheel by hand. Nothing should touch the brace bolt head or pinch the cable.
24. **Turn it onto its wheels**
   - Two people for this, and keep fingers clear of the wheels.
   - Slide four T-nuts into the top slot of each rail.
25. **Bolt the deck down**
   - First push eighteen long bolts up through the deck from below, with a washer under each head. A wrap of tape holds them.
   - Then set the deck on. Wide washers under every bolt. Snug only, since HDPE is soft and needs to move a little.
26. **Fit the grommets and tie mounts**
   - Press a grommet into each cable hole.
   - Screw the nine tie mounts to the deck. Go gently, HDPE strips easily.
27. **Screw the standoffs into the front plate**
   - Do all of this on the bench, not on the car. Finger tight, then a quarter turn.
28. **Mount the power parts**
   - Fuse, contactor, shunt and the small converter go on the long narrow plate. Each drive plate gets one brake resistor.
   - Thin thermal paste under the two brake resistors.
   - Each ODrive needs its own resistor. Never share one.
29. **Mount the two ODrives**
   - One on each drive plate, motor pads toward the back.
   - Thermal paste under the spreader and under the drive, a thin even film.
30. **Mount the small boards**
   - Hold boards by their edges, on an ESD mat if you have one.
31. **Set the Nucleo in its tray**
   - One screw holds each clip, the tray and the standoff together.
   - When your own STM32G474 board is ready, take the tray off and screw the board to the same four standoffs. Give it M3 holes 92 x 60 mm apart.
32. **Bolt the four plates to the deck**
   - Slip a nylon spacer over each upright bolt. They leave an air gap under the plates.
   - Front plate behind the mast, drive plates beside the battery, narrow plate along the back edge.
   - Add washers and lock nuts.
33. **Bolt down the battery tray**
   - The bolts reach the T-nuts you loaded in the cross members. Line those up with a thin pick.
34. **Put up the camera mast**
   - Fit the camera to the printed head first, then the head to the mast.
   - The two brackets bolt through the deck into the front cross member.
   - The mast stands left of center, seen from the front, so the camera sits on the center line.
35. **Fit the e-stop**
   - The e-stop screws come up from below.
36. **Wire the heavy power runs**
   - Battery not connected, and the main fuse out.
   - Run plus and minus side by side and tie them together every few inches.
   - Crimp a ring or ferrule on every end and cover each bare terminal.
   - Fit the precharge resistor across the contactor, in a path that the e-stop also cuts. Without it the contacts can weld shut.
   - Check plus and minus with a meter. ODrives can't take reversed power.
37. **Bring up the motor cables**
   - Tie each cable to the brace under the deck, clear of the tire, then come up through the grommet.
   - Leave a loose loop below the deck, so a tug pulls on the tie.
   - Tie it to the mount by the drive, then connect. Keep the thin hall wires a little apart from the thick ones.
38. **Run the two feeds to the front**
   - One pair feeds steering from after the contactor, so the e-stop is meant to cut it.
   - The other feeds the 5V converter from the fuse, so the Pi stays on.
   - Put a small fuse at the back end of each red and orange wire, sized to it.
   - Twist each pair, and tie it at the three mounts on the right side.
39. **Wire the e-stop loop**
   - Fuse the coil converter's feed too. Pressing the button should open the coil circuit and drop the contactor.
   - Click test it from a bench supply before the battery goes in.
40. **Wire the steering**
   - Set the 12V converter with a meter before you connect the driver.
   - Tie the motor and sensor wires to the nearest long bolt under the front plate, well clear of the crank and tie rod.
   - Turn the wheels fully both ways by hand and check that nothing pulls or rubs.
   - Keep the sensor wires apart from the motor pair. If the angle jumps, slow the I2C clock.
41. **Connect the Pi, camera and Nucleo**
   - Set the 5V converter with a meter first. Leave each plug a small loose curve.
   - The camera needs a flat Pi 5 cable, 300 mm long. It drops from the camera, passes beside the mast and stands straight up out of the Pi's camera port.
   - Let the spare length hang in one wide loop. Never crease it, and tape it loosely to the side of the mast.
   - Lift each socket's latch, check which way the contacts face, push the cable in square, then close the latch.
42. **Run the CAN cable down the left side**
   - One twisted pair: CAN board, left drive, then right drive. Keep it off the power side.
   - Tie it at the three mounts on the left. It crosses to the right behind the battery tray.
   - Put 120 ohm across each end only: at the CAN board and at the right drive.
43. **Strap in the battery last**
   - Press the e-stop in and leave the main fuse out until this is done.
   - The battery's lead faces the back, beside the fuse.
   - Foam on all four sides, then pull both straps tight. The pack shouldn't move when you shove it.
   - Leave a little slack in its lead, and connect the battery plug last of all.
44. **Check it before any power**
   - Tug every cable lightly. Its tie should take the pull, not the plug.
   - Rock each wheel and push the frame from corner to corner. Nothing should click or shift.
   - Roll it 30 feet by hand, then go around every bolt again.
   - First power: wheels off the ground, drives set to a low current limit, and test that the e-stop kills both motors and the steering.
   - Also switch off the remote and check that the wheels stop. Keep to walking pace until that works every time.
   - Keep fingers away from the steering arms while there is power.
   - Set the steering limits in firmware so the crank stops before the arms touch.
   - The car has no brake yet, so chock it when it's parked. Keep it out of rain, since the electronics are open.
