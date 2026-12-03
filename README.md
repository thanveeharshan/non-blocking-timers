# non-blocking-timers
# Timers and Non-Blocking Code (Arduino Uno)

This project rewrites a typical `delay()`-based loop so that nothing blocks and timing stays accurate. Two outputs run at different rates at the same time, with no `delay()` anywhere in the code.

## Files

| File | Purpose |
|---|---|
| `non_blocking.ino` | The non-blocking Arduino code |
| `wiring_diagram.png` | Wiring diagram |
| `diagram.json` | Wokwi simulator circuit (optional) |

## What it does

| Output | Rate | How it is timed |
|---|---|---|
| LED 1 on D8 | toggles every 250 ms | `millis()` comparison in `loop()` |
| LED 2 on D9 | toggles every 1 s | Timer1 hardware timer interrupt |

Every second the program also prints how many times `loop()` ran. A large number (tens of thousands on an Uno) shows the loop is never stuck waiting.

## Components

- Arduino Uno
- 2 x LED
- 2 x 220 ohm resistor

## Wiring

| Part | Connects to |
|---|---|
| LED 1 anode (+) via 220 ohm resistor | D8 |
| LED 2 anode (+) via 220 ohm resistor | D9 |
| Both LED cathodes (-) | GND |

See `wiring_diagram.png`.

## How to run

**On the Wokwi simulator**
1. Go to wokwi.com and start a new Arduino Uno project.
2. Paste in the code from `non_blocking.ino` and add two LEDs and two 220 ohm resistors as in the table above.
3. Press Start and open the Serial Monitor (115200 baud).

**On real hardware**
1. Wire the circuit as above.
2. Open `non_blocking.ino` in the Arduino IDE, select the board and port, and upload.
3. Open the Serial Monitor at 115200 baud.

## Why non-blocking?

`delay(1000)` stops the processor from doing anything else for a full second. With a delay-based loop, a second task such as a fast blink or reading a button gets delayed or missed. A common blocking version looks like this:

```cpp
void loop() {
  digitalWrite(8, HIGH);
  delay(250);
  digitalWrite(8, LOW);
  delay(250);
  // nothing else can happen during these 500 ms
}
```

In the non-blocking version the loop runs freely and each task only acts when its time is due:

- **millis():** the fast LED compares the current time with the last toggle time. The loop never waits, so other code keeps running. The interval is added to the last toggle time instead of resetting it to "now", which stops small delays from piling up as drift.
- **Timer1 interrupt:** the hardware timer counts independently of the code. Configured in CTC mode with a prescaler of 1024 and `OCR1A = 15624`, it fires exactly once per second (16 MHz / 1024 / 15625 = 1 Hz).
- **Small ISR:** the interrupt routine only sets a flag and increments a counter. The real work (toggling the LED, printing) happens in `loop()`, because long work inside an ISR can block other interrupts.
- **volatile and safe reads:** variables shared with the ISR are marked `volatile`, and `loop()` reads them with interrupts briefly disabled so a value is never read half-updated.

## Decisions

- Used Timer1 directly through registers instead of a library, so no extra libraries are needed.
- Chose 250 ms and 1 s so the two different rates are easy to see on the LEDs.
- Kept the ISR minimal and handled everything else in the main loop.
