#include <USB.h>
#include <USBHIDKeyboard.h>
#include <USBHIDMouse.h>

// Hardware
static constexpr uint8_t RUN_PIN    = D0;  // Button to GND
static constexpr uint8_t CANCEL_PIN = D1;  // Optional cancel button to GND

// Your monitor's physical resolution.
// Keep these fixed while using a coordinate sequence.
static constexpr uint16_t SCREEN_W = 2560;
static constexpr uint16_t SCREEN_H = 1600;

// ESP32 Arduino absolute HID-mouse range.
static constexpr int16_t HID_MAX = 32767;

USBHIDKeyboard Keyboard;
USBHIDAbsoluteMouse Mouse;

// Sequence language
enum class ActionType : uint8_t {
  TypeChar,
  PressKey,
  MoveTo,
  LeftClick,
  RightClick,
  MouseDownLeft,
  MouseUpLeft,
  Wait
};

struct Action {
  ActionType type;
  int32_t a;
  int32_t b;
};

// These are the commands you use inside USER SEQUENCE.
#define TYPE_CHAR(ch)    { ActionType::TypeChar,      (int32_t)(ch), 0 }
#define PRESS_KEY(key)   { ActionType::PressKey, (int32_t)(key), 0 }
#define MOVE_TO(x, y)    { ActionType::MoveTo,        (int32_t)(x),  (int32_t)(y) }
#define LEFT_CLICK()     { ActionType::LeftClick,     0, 0 }
#define RIGHT_CLICK()    { ActionType::RightClick,    0, 0 }
#define LEFT_DOWN()      { ActionType::MouseDownLeft, 0, 0 }
#define LEFT_UP()        { ActionType::MouseUpLeft,   0, 0 }
#define WAIT_MS(ms)      { ActionType::Wait,          (int32_t)(ms), 0 }

// USER SEQUENCE — edit this block
//
// Coordinates are PHYSICAL display pixels:
// top-left = (0, 0)
// bottom-right = (2559, 1599)
//
// Example sequence:
// type O, wait, move, click, move, click.
const Action USER_SEQUENCE[] = {
  TYPE_CHAR('O'),
  WAIT_MS(100),

  MOVE_TO(1470, 846),   // Replace with your first button location
  WAIT_MS(100),
  LEFT_CLICK(),
  WAIT_MS(100),

  MOVE_TO(1275, 984),  // Replace with your second button location
  WAIT_MS(100),
  LEFT_CLICK(),
  WAIT_MS(100),

  MOVE_TO(1200, 842),  // Replace with your second button location
  WAIT_MS(100),
  LEFT_CLICK(),
  WAIT_MS(100),

  PRESS_KEY(KEY_ESC),

  // Add more lines here, for example:
  // MOVE_TO(1000, 800),
  // WAIT_MS(80),
  // LEFT_CLICK(),
};

const size_t USER_SEQUENCE_COUNT =
  sizeof(USER_SEQUENCE) / sizeof(USER_SEQUENCE[0]);

// ─────────────────────────────────────────────────────────────────────────────
// HID helper functions
// ─────────────────────────────────────────────────────────────────────────────
bool cancelPressed() {
  return digitalRead(CANCEL_PIN) == LOW;
}

void releaseEverything() {
  Mouse.buttons(0);
  Keyboard.releaseAll();
}

int16_t pixelToHid(int32_t pixel, uint16_t sizePx) {
  if (pixel < 0) {
    pixel = 0;
  }

  if (pixel >= sizePx) {
    pixel = sizePx - 1;
  }

  return (int16_t)(
    ((int32_t)pixel * HID_MAX) / (sizePx - 1)
  );
}

void moveMouse(int32_t xPx, int32_t yPx) {
  const int16_t hidX = pixelToHid(xPx, SCREEN_W);
  const int16_t hidY = pixelToHid(yPx, SCREEN_H);

  Mouse.move(hidX, hidY);
}

void clickLeft() {
  Mouse.click(MOUSE_LEFT);
}

void clickRight() {
  Mouse.click(MOUSE_RIGHT);
}

bool waitOrCancel(uint32_t durationMs) {
  const uint32_t startMs = millis();

  while ((uint32_t)(millis() - startMs) < durationMs) {
    if (cancelPressed()) {
      releaseEverything();
      return false;
    }

    delay(1);
  }

  return true;
}

bool runSequence(const Action* sequence, size_t count) {
  for (size_t i = 0; i < count; i++) {
    if (cancelPressed()) {
      releaseEverything();
      return false;
    }

    const Action& step = sequence[i];

    switch (step.type) {
      case ActionType::TypeChar:
        Keyboard.write((uint8_t)step.a);
        break;

      case ActionType::PressKey:
        Keyboard.write((uint8_t)step.a);
        break;

      case ActionType::MoveTo:
        moveMouse(step.a, step.b);
        break;

      case ActionType::LeftClick:
        clickLeft();
        break;

      case ActionType::RightClick:
        clickRight();
        break;

      case ActionType::MouseDownLeft:
        Mouse.press(MOUSE_LEFT);
        break;

      case ActionType::MouseUpLeft:
        Mouse.release(MOUSE_LEFT);
        break;

      case ActionType::Wait:
        if (!waitOrCancel((uint32_t)step.a)) {
          return false;
        }
        break;
    }
  }

  releaseEverything();
  return true;
}

// ─────────────────────────────────────────────────────────────────────────────
// Button handling
// ─────────────────────────────────────────────────────────────────────────────
bool previousRunPressed = false;
uint32_t lastTriggerMs = 0;

void setup() {
  pinMode(RUN_PIN, INPUT_PULLUP);
  pinMode(CANCEL_PIN, INPUT_PULLUP);

  Keyboard.begin();
  Mouse.begin();
  USB.begin();

  delay(1200);  // Let Windows enumerate keyboard + absolute mouse.
}

void loop() {
  const bool runPressed = digitalRead(RUN_PIN) == LOW;
  const uint32_t now = millis();

  // Runs exactly once per button press.
  if (runPressed &&
      !previousRunPressed &&
      (now - lastTriggerMs > 150)) {

    runSequence(USER_SEQUENCE, USER_SEQUENCE_COUNT);
    lastTriggerMs = now;
  }

  previousRunPressed = runPressed;
  delay(5);
}