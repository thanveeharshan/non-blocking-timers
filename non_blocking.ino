// Non-blocking timing demo (Arduino Uno). No delay() anywhere.
// Two things happen at different rates:
//   1) LED on D8 blinks every 250 ms -> millis()-based timing
//   2) LED on D9 toggles every 1 s   -> Timer1 hardware timer interrupt
// The loop also counts how many times it runs each second, which shows
// that nothing is blocking it.

const int FAST_LED_PIN = 8;
const int SLOW_LED_PIN = 9;
const unsigned long FAST_INTERVAL_MS = 250;

unsigned long lastFastToggle = 0;
bool fastState = false;
bool slowState = false;
unsigned long loopCount = 0;

volatile bool tickFlag = false;      // set by the ISR once per second
volatile unsigned long seconds = 0;  // seconds since start (ISR-owned)

void setupTimer1() {
  noInterrupts();
  TCCR1A = 0;
  TCCR1B = 0;
  TCNT1 = 0;
  OCR1A = 15624;                        // 16 MHz / 1024 / 15625 = 1 Hz
  TCCR1B |= (1 << WGM12);               // CTC mode
  TCCR1B |= (1 << CS12) | (1 << CS10);  // prescaler 1024
  TIMSK1 |= (1 << OCIE1A);              // enable compare-match interrupt
  interrupts();
}

// Keep the ISR tiny: just set a flag and count. Real work happens in loop().
ISR(TIMER1_COMPA_vect) {
  tickFlag = true;
  seconds++;
}

void setup() {
  pinMode(FAST_LED_PIN, OUTPUT);
  pinMode(SLOW_LED_PIN, OUTPUT);
  Serial.begin(115200);
  setupTimer1();
}

void loop() {
  loopCount++;

  // Task 1: fast blink using millis(). Adding the interval (instead of
  // resetting to "now") keeps the average rate accurate with no drift.
  unsigned long now = millis();
  if (now - lastFastToggle >= FAST_INTERVAL_MS) {
    lastFastToggle += FAST_INTERVAL_MS;
    fastState = !fastState;
    digitalWrite(FAST_LED_PIN, fastState);
  }

  // Task 2: once-per-second work, triggered by the timer interrupt.
  if (tickFlag) {
    noInterrupts();            // read shared variables safely
    tickFlag = false;
    unsigned long s = seconds;
    interrupts();

    slowState = !slowState;
    digitalWrite(SLOW_LED_PIN, slowState);

    Serial.print("t = ");
    Serial.print(s);
    Serial.print(" s, loop runs in the last second: ");
    Serial.println(loopCount);
    loopCount = 0;
  }
}
