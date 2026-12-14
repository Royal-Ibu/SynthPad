/*
  SynthPad - V1 Firmware

  Hardware mapping is taken from my schematic file:
    Slider wiper: GPIO1
    Matrix rows:  GPIO2, GPIO3
    Matrix cols:  GPIO4, GPIO5, GPIO6
    Encoder A:    GPIO43 (board TX)
    Encoder B:    GPIO44 (board RX)
    Touch header: TOUCH1..TOUCH7 -> GPIO13..GPIO7
*/

#include <Arduino.h>
#include "USB.h"
#include "USBMIDI.h"

#if ARDUINO_USB_MODE
  #error "SynthPad needs Tools > USB Mode > USB-OTG (TinyUSB)."
#endif

// MIDI configuration

USBMIDI MIDI("SynthPad");

constexpr uint8_t MIDI_CHANNEL = 1;
constexpr uint8_t NOTE_VELOCITY = 96;
constexpr uint8_t SLIDER_CC_NUMBER = 1;  // Modulation wheel for the slider

// GPIO mapping

constexpr uint8_t SLIDER_PIN = 1;

constexpr uint8_t ROW_COUNT = 2;
constexpr uint8_t COLUMN_COUNT = 3;
constexpr uint8_t KEY_COUNT = ROW_COUNT * COLUMN_COUNT;

const uint8_t rowPins[ROW_COUNT] = {2, 3};
const uint8_t columnPins[COLUMN_COUNT] = {4, 5, 6};

// Encoder A is on the board's TX pad (GPIO43), B is on RX (GPIO44).
constexpr uint8_t ENCODER_A_PIN = 43;
constexpr uint8_t ENCODER_B_PIN = 44;

// TOUCH1 is GPIO13, TOUCH2 is GPIO12, ... TOUCH7 is GPIO7.
const uint8_t touchPins[7] = {13, 12, 11, 10, 9, 8, 7};
constexpr uint8_t TOUCH_COUNT = sizeof(touchPins) / sizeof(touchPins[0]);

// User-adjustable control behaviour

// Mechanical keys, ordered as SW1, SW2, SW3, SW4, SW5, SW6.
// Matrix order is row 0 left-to-right, then row 1 left-to-right.
const uint8_t keyBaseNotes[KEY_COUNT] = {60, 62, 64, 65, 67, 69};

// Capacitive pads TOUCH1 through TOUCH7, in connector order.
const uint8_t touchBaseNotes[TOUCH_COUNT] = {72, 74, 76, 77, 79, 81, 83};

constexpr int8_t MIN_OCTAVE_SHIFT = -2;
constexpr int8_t MAX_OCTAVE_SHIFT = 2;
constexpr int8_t ENCODER_DIRECTION = 1;  // Change to -1 to reverse the knob.
constexpr int8_t ENCODER_COUNTS_PER_STEP = 4;

constexpr uint32_t KEY_DEBOUNCE_MS = 10;
constexpr uint32_t TOUCH_DEBOUNCE_MS = 30;

// ESP32-S3 touch readings rise when a pad is touched
// I still have to tune these two values after testing the physical touch pads on the PCB
constexpr uint8_t TOUCH_THRESHOLD_PERCENT = 15;
constexpr uint32_t TOUCH_MIN_DELTA = 80;
constexpr uint8_t TOUCH_CALIBRATION_SAMPLES = 24;

constexpr uint32_t SLIDER_SAMPLE_INTERVAL_MS = 8;

// State

bool keyCandidate[KEY_COUNT] = {false};
bool keyStable[KEY_COUNT] = {false};
uint32_t keyLastChangeMs[KEY_COUNT] = {0};
int16_t keyActiveNote[KEY_COUNT] = {-1, -1, -1, -1, -1, -1};

bool touchCandidate[TOUCH_COUNT] = {false};
bool touchStable[TOUCH_COUNT] = {false};
uint32_t touchLastChangeMs[TOUCH_COUNT] = {0};
uint32_t touchBaseline[TOUCH_COUNT] = {0};
int16_t touchActiveNote[TOUCH_COUNT] = {-1, -1, -1, -1, -1, -1, -1};

int8_t octaveShift = 0;
uint8_t previousEncoderState = 0;
int8_t encoderAccumulator = 0;

float smoothedSlider = 0.0f;
uint8_t lastSliderCC = 255;
uint32_t lastSliderSampleMs = 0;

// Direction can be reversed with ENCODER_DIRECTION above.
const int8_t encoderTransitions[16] = {
   0, -1,  1,  0,
   1,  0,  0, -1,
  -1,  0,  0,  1,
   0,  1, -1,  0
};

// MIDI note helpers

uint8_t shiftedNote(uint8_t baseNote) {
  int note = static_cast<int>(baseNote) + (static_cast<int>(octaveShift) * 12);
  if (note < 0) note = 0;
  if (note > 127) note = 127;
  return static_cast<uint8_t>(note);
}

void startNote(int16_t &activeNote, uint8_t baseNote) {
  const uint8_t note = shiftedNote(baseNote);
  activeNote = note;
  MIDI.noteOn(note, NOTE_VELOCITY, MIDI_CHANNEL);
}

void stopNote(int16_t &activeNote) {
  if (activeNote >= 0) {
    MIDI.noteOff(static_cast<uint8_t>(activeNote), 0, MIDI_CHANNEL);
    activeNote = -1;
  }
}

// Mechanical key matrix

void scanKeyMatrix(bool pressed[KEY_COUNT]) {
  // The diodes in the schematic point from each column toward its row.
  // Therefore, drive one column HIGH and read the rows with pulldowns.
  for (uint8_t column = 0; column < COLUMN_COUNT; ++column) {
    digitalWrite(columnPins[column], HIGH);
    delayMicroseconds(5);

    for (uint8_t row = 0; row < ROW_COUNT; ++row) {
      const uint8_t keyIndex = row * COLUMN_COUNT + column;
      pressed[keyIndex] = (digitalRead(rowPins[row]) == HIGH);
    }

    digitalWrite(columnPins[column], LOW);
  }
}

void updateMechanicalKeys(uint32_t now) {
  bool rawPressed[KEY_COUNT] = {false};
  scanKeyMatrix(rawPressed);

  for (uint8_t key = 0; key < KEY_COUNT; ++key) {
    if (rawPressed[key] != keyCandidate[key]) {
      keyCandidate[key] = rawPressed[key];
      keyLastChangeMs[key] = now;
    }

    if (keyStable[key] != keyCandidate[key] &&
        (now - keyLastChangeMs[key]) >= KEY_DEBOUNCE_MS) {
      keyStable[key] = keyCandidate[key];

      if (keyStable[key]) {
        startNote(keyActiveNote[key], keyBaseNotes[key]);
      } else {
        stopNote(keyActiveNote[key]);
      }
    }
  }
}


// Capacitive touch pads

void calibrateTouchPads() {
  // Make sure to keep all pads untouched while this runs. It takes roughly half a second.
  for (uint8_t pad = 0; pad < TOUCH_COUNT; ++pad) {
    uint64_t total = 0;

    for (uint8_t sample = 0; sample < TOUCH_CALIBRATION_SAMPLES; ++sample) {
      total += touchRead(touchPins[pad]);
      delay(3);
    }

    touchBaseline[pad] = static_cast<uint32_t>(total / TOUCH_CALIBRATION_SAMPLES);
    if (touchBaseline[pad] == 0) {
      touchBaseline[pad] = 1;
    }
  }
}

void updateTouchPads(uint32_t now) {
  for (uint8_t pad = 0; pad < TOUCH_COUNT; ++pad) {
    const uint32_t reading = touchRead(touchPins[pad]);

    uint32_t threshold = (touchBaseline[pad] * TOUCH_THRESHOLD_PERCENT) / 100;
    if (threshold < TOUCH_MIN_DELTA) {
      threshold = TOUCH_MIN_DELTA;
    }

    const bool rawTouched = reading > (touchBaseline[pad] + threshold);

    // Slowly follow environmental drift while the pad is idle. Do not let a finger press pull the calibration baseline upward.
    if (!rawTouched && !touchStable[pad]) {
      touchBaseline[pad] = ((touchBaseline[pad] * 63UL) + reading) / 64UL;
    }

    if (rawTouched != touchCandidate[pad]) {
      touchCandidate[pad] = rawTouched;
      touchLastChangeMs[pad] = now;
    }

    if (touchStable[pad] != touchCandidate[pad] &&
        (now - touchLastChangeMs[pad]) >= TOUCH_DEBOUNCE_MS) {
      touchStable[pad] = touchCandidate[pad];

      if (touchStable[pad]) {
        startNote(touchActiveNote[pad], touchBaseNotes[pad]);
      } else {
        stopNote(touchActiveNote[pad]);
      }
    }
  }
}

// Rotary encoder: change the octave for new notes

uint8_t readEncoderState() {
  const uint8_t a = (digitalRead(ENCODER_A_PIN) == HIGH) ? 1 : 0;
  const uint8_t b = (digitalRead(ENCODER_B_PIN) == HIGH) ? 1 : 0;
  return static_cast<uint8_t>((a << 1) | b);
}

void changeOctave(int8_t direction) {
  const int8_t nextShift = octaveShift + (direction * ENCODER_DIRECTION);

  if (nextShift >= MIN_OCTAVE_SHIFT && nextShift <= MAX_OCTAVE_SHIFT) {
    octaveShift = nextShift;
  }
}

void updateRotaryEncoder() {
  const uint8_t currentState = readEncoderState();
  const uint8_t tableIndex = static_cast<uint8_t>((previousEncoderState << 2) | currentState);

  encoderAccumulator += encoderTransitions[tableIndex];
  previousEncoderState = currentState;

  if (encoderAccumulator >= ENCODER_COUNTS_PER_STEP) {
    changeOctave(1);
    encoderAccumulator = 0;
  } else if (encoderAccumulator <= -ENCODER_COUNTS_PER_STEP) {
    changeOctave(-1);
    encoderAccumulator = 0;
  }
}

// Slide potentiometer: MIDI CC1 (Modulation)

void updateSlider(uint32_t now) {
  if ((now - lastSliderSampleMs) < SLIDER_SAMPLE_INTERVAL_MS) {
    return;
  }
  lastSliderSampleMs = now;

  const uint16_t rawValue = analogRead(SLIDER_PIN);
  smoothedSlider = (smoothedSlider * 0.80f) + (static_cast<float>(rawValue) * 0.20f);

  const uint8_t ccValue = static_cast<uint8_t>((smoothedSlider * 127.0f) / 4095.0f);

  if (ccValue != lastSliderCC) {
    MIDI.controlChange(SLIDER_CC_NUMBER, ccValue, MIDI_CHANNEL);
    lastSliderCC = ccValue;
  }
}

// Arduino setup and main loop

void setup() {
  // Matrix rows are inputs with pulldowns, columns are driven one at a time.
  for (uint8_t row = 0; row < ROW_COUNT; ++row) {
    pinMode(rowPins[row], INPUT_PULLDOWN);
  }

  for (uint8_t column = 0; column < COLUMN_COUNT; ++column) {
    pinMode(columnPins[column], OUTPUT);
    digitalWrite(columnPins[column], LOW);
  }

  // The encoder common pin is connected to GND in the schematic.
  pinMode(ENCODER_A_PIN, INPUT_PULLUP);
  pinMode(ENCODER_B_PIN, INPUT_PULLUP);
  previousEncoderState = readEncoderState();

  pinMode(SLIDER_PIN, INPUT);
  analogReadResolution(12);
  smoothedSlider = static_cast<float>(analogRead(SLIDER_PIN));

  // Set untouched baselines for the seven ESP32-S3 touch inputs.
  calibrateTouchPads();

  // Start the USB MIDI interface. No external MIDI library is required when using Arduino-ESP32 3.x with USB Mode set to USB-OTG (TinyUSB).
  MIDI.begin();
  USB.begin();
}

void loop() {
  const uint32_t now = millis();

  updateMechanicalKeys(now);
  updateRotaryEncoder();
  updateTouchPads(now);
  updateSlider(now);
}

// End of program!
