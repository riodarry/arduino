#include <OneButton.h>

enum AppState {
  OFF,
  ROUGE_FIXE,
  JAUNE_FIXE,
  VERT_FIXE,
  NORMAL,
  JAUNE_CLIGNOTE,
  ROUGE_JAUNE_CLIGNOTE,
  TOUT_CLIGNOTE,
  CHENILLARD,
  GRADUATION
};

AppState appState = OFF;

const int redPin = 9;
const int yellowPin = 10;
const int greenPin = 11;
const int buttonPin = 2;

OneButton button(buttonPin, true);

unsigned long currentTime = 0;

void setup() {
  Serial.begin(115200);

  pinMode(redPin, OUTPUT);
  pinMode(yellowPin, OUTPUT);
  pinMode(greenPin, OUTPUT);

  button.attachClick(nextState);
  button.attachDoubleClick(turnOff);
  button.attachLongPressStart(goGraduation);

  allOff();

  Serial.println("Clic = prochain mode");
  Serial.println("Double clic = OFF");
  Serial.println("Appui long = GRADUATION");
}

void loop() {
  currentTime = millis();

  button.tick();
  stateManager(currentTime);
}

void nextState() {
  appState = (AppState)(appState + 1);

  if (appState > GRADUATION) {
    appState = OFF;
  }

  allOff();
}

void turnOff() {
  appState = OFF;
  allOff();
}

void goGraduation() {
  appState = GRADUATION;
  allOff();
}

void stateManager(unsigned long ct) {
  switch (appState) {
    case OFF:
      allOff();
      break;

    case ROUGE_FIXE:
      setLight(255, 0, 0);
      break;

    case JAUNE_FIXE:
      setLight(0, 255, 0);
      break;

    case VERT_FIXE:
      setLight(0, 0, 255);
      break;

    case NORMAL:
      normalState(ct);
      break;

    case JAUNE_CLIGNOTE:
      yellowBlinkState(ct);
      break;

    case ROUGE_JAUNE_CLIGNOTE:
      redYellowBlinkState(ct);
      break;

    case TOUT_CLIGNOTE:
      allBlinkState(ct);
      break;

    case CHENILLARD:
      chenillardState(ct);
      break;

    case GRADUATION:
      graduationState(ct);
      break;
  }
}

void normalState(unsigned long ct) {
  static unsigned long lastTime = 0;
  static int step = 0;

  if (ct - lastTime >= 1000) {
    lastTime = ct;
    step++;

    if (step > 2) {
      step = 0;
    }
  }

  if (step == 0) {
    setLight(255, 0, 0);
  }
  else if (step == 1) {
    setLight(0, 0, 255);
  }
  else {
    setLight(0, 255, 0);
  }
}

void yellowBlinkState(unsigned long ct) {
  static unsigned long lastTime = 0;
  static bool isOn = false;

  if (ct - lastTime >= 500) {
    lastTime = ct;
    isOn = !isOn;
  }

  if (isOn) {
    setLight(0, 255, 0);
  }
  else {
    allOff();
  }
}

void redYellowBlinkState(unsigned long ct) {
  static unsigned long lastTime = 0;
  static bool redTurn = true;

  if (ct - lastTime >= 500) {
    lastTime = ct;
    redTurn = !redTurn;
  }

  if (redTurn) {
    setLight(255, 0, 0);
  }
  else {
    setLight(0, 255, 0);
  }
}

void allBlinkState(unsigned long ct) {
  static unsigned long lastTime = 0;
  static bool isOn = false;

  if (ct - lastTime >= 500) {
    lastTime = ct;
    isOn = !isOn;
  }

  if (isOn) {
    setLight(255, 255, 255);
  }
  else {
    allOff();
  }
}

void chenillardState(unsigned long ct) {
  static unsigned long lastTime = 0;
  static int step = 0;

  if (ct - lastTime >= 300) {
    lastTime = ct;
    step++;

    if (step > 2) {
      step = 0;
    }
  }

  if (step == 0) {
    setLight(255, 0, 0);
  }
  else if (step == 1) {
    setLight(0, 255, 0);
  }
  else {
    setLight(0, 0, 255);
  }
}

void graduationState(unsigned long ct) {
  static unsigned long lastTime = 0;
  static int intensite = 0;
  static int direction = 5;

  if (ct - lastTime >= 30) {
    lastTime = ct;

    intensite = intensite + direction;

    if (intensite >= 255) {
      intensite = 255;
      direction = -5;
    }

    if (intensite <= 0) {
      intensite = 0;
      direction = 5;
    }

    setLight(intensite, intensite, intensite);
  }
}

void setLight(int red, int yellow, int green) {
  analogWrite(redPin, red);
  analogWrite(yellowPin, yellow);
  analogWrite(greenPin, green);
}

void allOff() {
  setLight(0, 0, 0);
}