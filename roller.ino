/*
setup: 

2. Arduino IDE Setup

Before uploading the code, configure your board settings in the Arduino IDE so your computer recognises it as a USB device:
1. Select your board under Tools > Board (e.g., ESP32S3 Dev Module).
2. Go to Tools > USB Mode and set it to USB-OTG (TinyUSB).
3. Go to Tools > USB CDC On Boot and set it to Enabled (optional, helpful if you still want Serial Monitor output).

*/

#include "USB.h"
#include "USBHIDMouse.h"
#include "USBHIDKeyboard.h" // 1. Add the Keyboard library

USBHIDMouse Mouse;
USBHIDKeyboard Keyboard;    // 2. Declare the Keyboard object

// Rotary Encoder Pins
const int pinCLK = 4;
const int pinDT  = 5;
const int pinSW  = 6;

// RGB LED Pins
const int pinRed   = 7;
const int pinGreen = 8;
const int pinBlue  = 9;

// Quadrature state tracking
uint8_t prevNextCode = 0;
uint16_t store = 0;

// Button debouncing variables
int lastButtonState = HIGH;
int buttonState = HIGH;
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;

// Non-blocking LED timer
unsigned long ledActionTime = 0;
const unsigned long ledFlashDuration = 80; // Flash duration in milliseconds
bool ledActive = false;

// Helper function to set RGB color (0-255)
void setRGB(uint8_t r, uint8_t g, uint8_t b) {
  // For Common-Cathode RGB LED. 
  // If using Common-Anode (longest leg to 3V3), change to: analogWrite(pin, 255 - val)
  analogWrite(pinRed, r);
  analogWrite(pinGreen, g);
  analogWrite(pinBlue, b);
}

void triggerLedFlash(uint8_t r, uint8_t g, uint8_t b) {
  setRGB(r, g, b);
  ledActionTime = millis();
  ledActive = true;
}

void setup() {
  pinMode(pinCLK, INPUT_PULLUP);
  pinMode(pinDT, INPUT_PULLUP);
  pinMode(pinSW, INPUT_PULLUP);

  pinMode(pinRed, OUTPUT);
  pinMode(pinGreen, OUTPUT);
  pinMode(pinBlue, OUTPUT);

  Mouse.begin();
  Keyboard.begin(); // 3. Initialise Keyboard
  USB.begin();

  // Set idle status color: Dim Blue
  setRGB(0, 0, 15);
}

int8_t readRotary() {
  static int8_t rot_enc_table[] = {0,1,1,0,1,0,0,1,1,0,0,1,0,1,1,0};

  prevNextCode <<= 2;
  if (digitalRead(pinDT))  prevNextCode |= 0x02;
  if (digitalRead(pinCLK)) prevNextCode |= 0x01;
  prevNextCode &= 0x0f;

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
    Mouse.move(0, 0, direction);
    if (direction > 0) {
      triggerLedFlash(0, 200, 0); // Flash Green for Scroll Up
    } else {
      triggerLedFlash(200, 0, 0); // Flash Red for Scroll Down
    }
  }

  // 2. Handle Debounced Button -> Keyboard String
  int reading = digitalRead(pinSW);
  if (reading != lastButtonState) {
    lastDebounceTime = millis();
  }

  if ((millis() - lastDebounceTime) > debounceDelay) {
    if (reading != buttonState) {
      buttonState = reading;
      if (buttonState == LOW) {
        // 4. Send string instead of middle-click (change text as needed)
        //Keyboard.print("Hello World"); 
        // Tip: Use Keyboard.println("Hello World"); if you also want it to press Enter
        Keyboard.println("xxxxxxxx");
        
        triggerLedFlash(0, 150, 255); // Flash Cyan/Blue for Button Press
      }
    }
  }
  lastButtonState = reading;

  // 3. Reset LED back to Idle Dim Blue after flash finishes
  if (ledActive && (millis() - ledActionTime >= ledFlashDuration)) {
    setRGB(0, 0, 15);
    ledActive = false;
  }
}
