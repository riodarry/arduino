#include <OneButton.h>

enum AppState {
  OFF,
  NORMAL,
  RED_FIXED,
  YELLOW_FIXED,
  GREEN_FIXED
};

AppState appState = OFF;

unsigned long currentTime = 0;

const int redPin = 8;
const int yellowPin = 9;
const int greenPin = 10;
const int buttonPin = 2;

OneButton button(buttonPin, true);

char serialCommand = '\0';

void stateManager(unsigned long ct);

void offState(unsigned long ct);
void normalState(unsigned long ct);
void redFixedState(unsigned long ct);
void yellowFixedState(unsigned long ct);
void greenFixedState(unsigned long ct);

void readSerialTask(unsigned long ct);

void clickButton();
void doubleClickButton();
void longPressButton();

void allLightsOff();
void setTrafficLight(bool red, bool yellow, bool green);

void setup() {
  Serial.begin(115200);

  pinMode(redPin, OUTPUT);
  pinMode(yellowPin, OUTPUT);
  pinMode(greenPin, OUTPUT);

  button.attachClick(clickButton);
  button.attachDoubleClick(doubleClickButton);
  button.attachLongPressStart(longPressButton);

  allLightsOff();

  Serial.println("Feu de signalisation pret");
  Serial.println("Commandes :");
  Serial.println("cmd:0 = eteindre");
  Serial.println("cmd:1 = mode normal");
  Serial.println("cmd:2 = rouge fixe");
  Serial.println("cmd:3 = jaune fixe");
  Serial.println("cmd:4 = vert fixe");
  Serial.println("Bouton : clic simple = normal");
  Serial.println("Bouton : double clic = eteindre");
  Serial.println("Bouton : appui long = jaune fixe");
}

void loop() {
  currentTime = millis();

  button.tick();
  readSerialTask(currentTime);
  stateManager(currentTime);
}

void readSerialTask(unsigned long ct) {
  if (Serial.available() > 0) {
    String command = Serial.readStringUntil('\n');
    command.trim();

    if (!command.startsWith("cmd:")) {
      Serial.print("Commande non definie : ");
      Serial.println(command);
      return;
    }

    if (command.length() < 5) {
      Serial.print("Commande incomplete : ");
      Serial.println(command);
      return;
    }

    char value = command.charAt(4);

    switch (value) {
      case '0':
      case '1':
      case '2':
      case '3':
      case '4':
        serialCommand = value;
        Serial.print("Commande recue : ");
        Serial.println(command);
        break;

      default:
        Serial.print("Commande non definie : ");
        Serial.println(command);
        break;
    }
  }
}

void clickButton() {
  serialCommand = '1';
  Serial.println("Bouton : clic simple -> NORMAL");
}

void doubleClickButton() {
  serialCommand = '0';
  Serial.println("Bouton : double clic -> OFF");
}

void longPressButton() {
  serialCommand = '3';
  Serial.println("Bouton : appui long -> JAUNE FIXE");
}

void stateManager(unsigned long ct) {
  switch (appState) {
    case OFF:
      offState(ct);
      break;

    case NORMAL:
      normalState(ct);
      break;

    case RED_FIXED:
      redFixedState(ct);
      break;

    case YELLOW_FIXED:
      yellowFixedState(ct);
      break;

    case GREEN_FIXED:
      greenFixedState(ct);
      break;
  }
}

void offState(unsigned long ct) {
  static bool firstTime = true;

  if (firstTime) {
    allLightsOff();
    Serial.println("Etat : OFF");
    firstTime = false;
    return;
  }

  if (serialCommand == '1') {
    serialCommand = '\0';
    firstTime = true;
    appState = NORMAL;
    return;
  }

  if (serialCommand == '2') {
    serialCommand = '\0';
    firstTime = true;
    appState = RED_FIXED;
    return;
  }

  if (serialCommand == '3') {
    serialCommand = '\0';
    firstTime = true;
    appState = YELLOW_FIXED;
    return;
  }

  if (serialCommand == '4') {
    serialCommand = '\0';
    firstTime = true;
    appState = GREEN_FIXED;
    return;
  }

  if (serialCommand == '0') {
    serialCommand = '\0';
  }
}

void normalState(unsigned long ct) {
  static bool firstTime = true;
  static unsigned long lastTime = 0;
  static int step = 0;

  if (firstTime) {
    Serial.println("Etat : NORMAL");
    lastTime = ct;
    step = 0;
    setTrafficLight(true, false, false);
    firstTime = false;
    return;
  }

  if (serialCommand == '0') {
    serialCommand = '\0';
    firstTime = true;
    appState = OFF;
    return;
  }

  if (serialCommand == '2') {
    serialCommand = '\0';
    firstTime = true;
    appState = RED_FIXED;
    return;
  }

  if (serialCommand == '3') {
    serialCommand = '\0';
    firstTime = true;
    appState = YELLOW_FIXED;
    return;
  }

  if (serialCommand == '4') {
    serialCommand = '\0';
    firstTime = true;
    appState = GREEN_FIXED;
    return;
  }

  if (serialCommand == '1') {
    serialCommand = '\0';
  }

  if (ct - lastTime >= 1000) {
    lastTime = ct;
    step++;

    if (step > 2) {
      step = 0;
    }

    if (step == 0) {
      setTrafficLight(true, false, false);
    } else if (step == 1) {
      setTrafficLight(false, false, true);
    } else if (step == 2) {
      setTrafficLight(false, true, false);
    }
  }
}

void redFixedState(unsigned long ct) {
  static bool firstTime = true;

  if (firstTime) {
    setTrafficLight(true, false, false);
    Serial.println("Etat : ROUGE FIXE");
    firstTime = false;
    return;
  }

  if (serialCommand == '0') {
    serialCommand = '\0';
    firstTime = true;
    appState = OFF;
    return;
  }

  if (serialCommand == '1') {
    serialCommand = '\0';
    firstTime = true;
    appState = NORMAL;
    return;
  }

  if (serialCommand == '3') {
    serialCommand = '\0';
    firstTime = true;
    appState = YELLOW_FIXED;
    return;
  }

  if (serialCommand == '4') {
    serialCommand = '\0';
    firstTime = true;
    appState = GREEN_FIXED;
    return;
  }

  if (serialCommand == '2') {
    serialCommand = '\0';
  }
}

void yellowFixedState(unsigned long ct) {
  static bool firstTime = true;

  if (firstTime) {
    setTrafficLight(false, true, false);
    Serial.println("Etat : JAUNE FIXE");
    firstTime = false;
    return;
  }

  if (serialCommand == '0') {
    serialCommand = '\0';
    firstTime = true;
    appState = OFF;
    return;
  }

  if (serialCommand == '1') {
    serialCommand = '\0';
    firstTime = true;
    appState = NORMAL;
    return;
  }

  if (serialCommand == '2') {
    serialCommand = '\0';
    firstTime = true;
    appState = RED_FIXED;
    return;
  }

  if (serialCommand == '4') {
    serialCommand = '\0';
    firstTime = true;
    appState = GREEN_FIXED;
    return;
  }

  if (serialCommand == '3') {
    serialCommand = '\0';
  }
}

void greenFixedState(unsigned long ct) {
  static bool firstTime = true;

  if (firstTime) {
    setTrafficLight(false, false, true);
    Serial.println("Etat : VERT FIXE");
    firstTime = false;
    return;
  }

  if (serialCommand == '0') {
    serialCommand = '\0';
    firstTime = true;
    appState = OFF;
    return;
  }

  if (serialCommand == '1') {
    serialCommand = '\0';
    firstTime = true;
    appState = NORMAL;
    return;
  }

  if (serialCommand == '2') {
    serialCommand = '\0';
    firstTime = true;
    appState = RED_FIXED;
    return;
  }

  if (serialCommand == '3') {
    serialCommand = '\0';
    firstTime = true;
    appState = YELLOW_FIXED;
    return;
  }

  if (serialCommand == '4') {
    serialCommand = '\0';
  }
}

void allLightsOff() {
  digitalWrite(redPin, LOW);
  digitalWrite(yellowPin, LOW);
  digitalWrite(greenPin, LOW);
}

void setTrafficLight(bool red, bool yellow, bool green) {
  digitalWrite(redPin, red);
  digitalWrite(yellowPin, yellow);
  digitalWrite(greenPin, green);
}