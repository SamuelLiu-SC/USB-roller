#include "USB.h"
#include "USBHIDMouse.h"

USBHIDMouse Mouse;

// Pin definitions for ESP32-S3 SuperMini
const int pinCLK = 4;
const int pinDT  = 5;
const int pinSW  = 6;

// Quadrature state tracking
uint8_t prevNextCode = 0;
uint16_t store = 0;

// Button debouncing variables
int lastButtonState = HIGH;
int buttonState = HIGH;
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50; // 50ms debounce for push button

void setup() {
  pinMode(pinCLK, INPUT_PULLUP);
  pinMode(pinDT, INPUT_PULLUP);
  pinMode(pinSW, INPUT_PULLUP);

  Mouse.begin();
  USB.begin();
}

// Reads and validates rotary encoder transitions using a state table
// Returns: 1 (clockwise), -1 (counter-clockwise), or 0 (bounce/invalid)
int8_t readRotary() {
  static int8_t rot_enc_table[] = {0,1,1,0,1,0,0,1,1,0,0,1,0,1,1,0};

  prevNextCode <<= 2;
  if (digitalRead(pinDT))  prevNextCode |= 0x02;
  if (digitalRead(pinCLK)) prevNextCode |= 0x01;
  prevNextCode &= 0x0f;

  // If valid state transition, store it
  if (rot_enc_table[prevNextCode]) {
    store <<= 4;
    store |= prevNextCode;
    if ((store & 0xff) == 0x2b) return -1;
    if ((store & 0xff) == 0x17) return 1;
  }
  return 0;
}

void loop() {
  // 1. Handle Debounced Scroll Wheel
  int8_t direction = readRotary();
  if (direction != 0) {
    // Change 'direction' to '-direction' if scrolling is inverted
    Mouse.move(0, 0, direction); 
  }

  // 2. Handle Debounced Middle-Click Button
  int reading = digitalRead(pinSW);
  if (reading != lastButtonState) {
    lastDebounceTime = millis();
  }

  if ((millis() - lastDebounceTime) > debounceDelay) {
    if (reading != buttonState) {
      buttonState = reading;
      if (buttonState == LOW) {
        Mouse.click(MOUSE_MIDDLE);
      }
    }
  }
  lastButtonState = reading;
}
