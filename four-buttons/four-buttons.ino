#include <USB.h>
#include <USBHIDKeyboard.h>
#include <USBHIDMouse.h>

// ─────────────────────────────────────────────────────────────────────────────
// Hardware: each button connects its pin to GND.
// ─────────────────────────────────────────────────────────────────────────────
static constexpr uint8_t BUTTON_PINS[] = { D0, D1, D2, D3 };
static constexpr size_t BUTTON_COUNT =
  sizeof(BUTTON_PINS) / sizeof(BUTTON_PINS[0]);

// Monitor physical resolution.
static constexpr uint16_t SCREEN_W = 2560;
static constexpr uint16_t SCREEN_H = 1600;

// USB absolute-mouse coordinate range.
static constexpr int16_t HID_MAX = 32767;

// Ignore repeated triggers for this long after a press.
static constexpr uint32_t DEBOUNCE_MS = 150;

USBHIDKeyboard Keyboard;
USBHIDAbsoluteMouse Mouse;

// ─────────────────────────────────────────────────────────────────────────────
// Sequence language
// ─────────────────────────────────────────────────────────────────────────────
enum class ActionType : uint8_t {
  TypeChar,
  TypeText,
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
  const char *text;
};

// Commands available inside the sequences below.
#define TYPE_CHAR(ch)      { ActionType::TypeChar,      (int32_t)(ch), 0, nullptr }
#define TYPE_TEXT(str)     { ActionType::TypeText,      0, 0, (str) }
#define PRESS_KEY(key)     { ActionType::PressKey,      (int32_t)(key), 0, nullptr }
#define MOVE_TO(x, y)      { ActionType::MoveTo,        (int32_t)(x), (int32_t)(y), nullptr }
#define LEFT_CLICK()       { ActionType::LeftClick,     0, 0, nullptr }
#define RIGHT_CLICK()      { ActionType::RightClick,    0, 0, nullptr }
#define LEFT_DOWN()        { ActionType::MouseDownLeft, 0, 0, nullptr }
#define LEFT_UP()          { ActionType::MouseUpLeft,   0, 0, nullptr }
#define WAIT_MS(ms)        { ActionType::Wait,          (int32_t)(ms), 0, nullptr }

#define ARRAY_COUNT(arr) (sizeof(arr) / sizeof((arr)[0]))

// ─────────────────────────────────────────────────────────────────────────────
// USER CONFIGURATION
//
// Coordinates are PHYSICAL screen pixels:
// top-left = (0, 0)
// bottom-right = (2559, 1599)
//
// Edit only the four sequences in this section.
// ─────────────────────────────────────────────────────────────────────────────

// Button on D0
const Action SEQUENCE_D0[] = {
  TYPE_CHAR('O'),
  WAIT_MS(20),

  MOVE_TO(1620, 846),
  WAIT_MS(20),
  LEFT_CLICK(),
  WAIT_MS(20),

  MOVE_TO(1275, 984),
  WAIT_MS(20),
  LEFT_CLICK(),
  WAIT_MS(20),

  MOVE_TO(1200, 842),
  WAIT_MS(20),
  LEFT_CLICK(),
  WAIT_MS(20),

  PRESS_KEY(KEY_ESC),
};

// Button on D1
const Action SEQUENCE_D1[] = {
  TYPE_CHAR('O'),
  WAIT_MS(20),

  MOVE_TO(1550, 846),
  WAIT_MS(20),
  LEFT_CLICK(),
  WAIT_MS(20),

  MOVE_TO(1275, 984),
  WAIT_MS(20),
  LEFT_CLICK(),
  WAIT_MS(20),

  MOVE_TO(1200, 842),
  WAIT_MS(20),
  LEFT_CLICK(),
  WAIT_MS(20),

  PRESS_KEY(KEY_ESC),
};

// Button on D2
const Action SEQUENCE_D2[] = {
  TYPE_CHAR('O'),
  WAIT_MS(20),

  MOVE_TO(1470, 846),
  WAIT_MS(20),
  LEFT_CLICK(),
  WAIT_MS(20),

  MOVE_TO(1275, 984),
  WAIT_MS(20),
  LEFT_CLICK(),
  WAIT_MS(20),

  MOVE_TO(1200, 842),
  WAIT_MS(20),
  LEFT_CLICK(),
  WAIT_MS(20),

  PRESS_KEY(KEY_ESC),
};

// Button on D3
const Action SEQUENCE_D3[] = {
  TYPE_CHAR('O'),
  WAIT_MS(20),

  MOVE_TO(1390, 846),
  WAIT_MS(20),
  LEFT_CLICK(),
  WAIT_MS(20),

  MOVE_TO(1275, 984),
  WAIT_MS(20),
  LEFT_CLICK(),
  WAIT_MS(20),

  MOVE_TO(1200, 842),
  WAIT_MS(20),
  LEFT_CLICK(),
  WAIT_MS(20),

  PRESS_KEY(KEY_ESC),
};

struct Sequence {
  const Action *actions;
  size_t count;
};

const Sequence BUTTON_SEQUENCES[BUTTON_COUNT] = {
  { SEQUENCE_D0, ARRAY_COUNT(SEQUENCE_D0) },
  { SEQUENCE_D1, ARRAY_COUNT(SEQUENCE_D1) },
  { SEQUENCE_D2, ARRAY_COUNT(SEQUENCE_D2) },
  { SEQUENCE_D3, ARRAY_COUNT(SEQUENCE_D3) },
};

// ─────────────────────────────────────────────────────────────────────────────
// HID helper functions
// ─────────────────────────────────────────────────────────────────────────────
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

bool runSequence(const Sequence &sequence) {
  for (size_t i = 0; i < sequence.count; i++) {
    const Action &step = sequence.actions[i];

    switch (step.type) {
      case ActionType::TypeChar:
        Keyboard.write((uint8_t)step.a);
        break;

      case ActionType::TypeText:
        Keyboard.print(step.text);
        break;

      case ActionType::PressKey:
        Keyboard.write((uint8_t)step.a);
        break;

      case ActionType::MoveTo:
        moveMouse(step.a, step.b);
        break;

      case ActionType::LeftClick:
        Mouse.click(MOUSE_LEFT);
        break;

      case ActionType::RightClick:
        Mouse.click(MOUSE_RIGHT);
        break;

      case ActionType::MouseDownLeft:
        Mouse.press(MOUSE_LEFT);
        break;

      case ActionType::MouseUpLeft:
        Mouse.release(MOUSE_LEFT);
        break;

      case ActionType::Wait:
        delay((uint32_t)step.a);
        break;

      default:
        releaseEverything();
        return false;
    }
  }

  releaseEverything();
  return true;
}

// ─────────────────────────────────────────────────────────────────────────────
// Four-button handling
// ─────────────────────────────────────────────────────────────────────────────
bool previousPressed[BUTTON_COUNT] = { false, false, false, false };
uint32_t lastTriggerMs[BUTTON_COUNT] = { 0, 0, 0, 0 };

// Prevents another sequence from starting until every button is released.
bool waitForAllButtonsReleased = false;

bool allButtonsReleased() {
  for (size_t i = 0; i < BUTTON_COUNT; i++) {
    if (digitalRead(BUTTON_PINS[i]) == LOW) {
      return false;
    }
  }

  return true;
}

void setup() {
  for (size_t i = 0; i < BUTTON_COUNT; i++) {
    pinMode(BUTTON_PINS[i], INPUT_PULLUP);
  }

  Keyboard.begin();
  Mouse.begin();
  USB.begin();

  delay(1200);  // Let Windows enumerate the HID devices.
}

void loop() {
  const uint32_t now = millis();

  // After a sequence, require all buttons to be released before allowing another.
  if (waitForAllButtonsReleased) {
    for (size_t i = 0; i < BUTTON_COUNT; i++) {
      previousPressed[i] = (digitalRead(BUTTON_PINS[i]) == LOW);
    }

    if (allButtonsReleased()) {
      waitForAllButtonsReleased = false;
    }

    delay(5);
    return;
  }

  for (size_t i = 0; i < BUTTON_COUNT; i++) {
    const bool pressed = (digitalRead(BUTTON_PINS[i]) == LOW);

    if (pressed &&
        !previousPressed[i] &&
        (now - lastTriggerMs[i] > DEBOUNCE_MS)) {

      runSequence(BUTTON_SEQUENCES[i]);

      lastTriggerMs[i] = millis();
      waitForAllButtonsReleased = true;
      return;
    }

    previousPressed[i] = pressed;
  }

  delay(5);
}