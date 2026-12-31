#include <OneButton.h>

enum AppState {
  STOP,
  STATE_A,
  STATE_B,
  STATE_C,
  STATE_LONG_PRESS
};

AppState appState = STOP;

unsigned long currentTime = 0;

const int led1Pin = 8;
const int led2Pin = 9;
const int led3Pin = 10;
const int buttonPin = 2;

OneButton button(buttonPin, true, true);

bool buttonPressed = false;
bool buttonLongPressed = false;
char serialCommand = '\0';

#pragma region Prototypes

void stateManager(unsigned long ct);

void stopState(unsigned long ct);
void stateA(unsigned long ct);
void stateB(unsigned long ct);
void stateC(unsigned long ct);
void stateLongPress(unsigned long ct);

void buttonClick();
void buttonLongPress();
void readSerialTask(unsigned long ct);

void allLedsOff();

#pragma endregion

#pragma region Setup-loop

void setup() {
  Serial.begin(115200);

  pinMode(led1Pin, OUTPUT);
  pinMode(led2Pin, OUTPUT);
  pinMode(led3Pin, OUTPUT);

  allLedsOff();

  button.setDebounceMs(50);
  button.setClickMs(250);
  button.setPressMs(1000);
  button.attachClick(buttonClick);
  button.attachLongPressStop(buttonLongPress);

  Serial.println("Programme pret");
  Serial.println("Commandes : 0=STOP, 1=STATE_A, 2=STATE_B, 3=STATE_C");
  Serial.println("Long appui dans STOP : les 3 DELs s'allument graduellement");
}

void loop() {
  currentTime = millis();

  button.tick();
  readSerialTask(currentTime);
  stateManager(currentTime);
}

#pragma endregion

#pragma region Bouton et serie

void buttonClick() {
  buttonPressed = true;
}

void buttonLongPress() {
  buttonLongPressed = true;
}

void readSerialTask(unsigned long ct) {
  while (Serial.available() > 0) {
    char command = Serial.read();

    switch (command) {
      case '0':
      case '1':
      case '2':
      case '3':
        serialCommand = command;
        Serial.print("Commande recue : ");
        Serial.println(command);
        break;

      case '\n':
      case '\r':
        break;

      default:
        Serial.print("Commande non definie : ");
        Serial.println(command);
        break;
    }
  }
}

#pragma endregion

#pragma region State manager

void stateManager(unsigned long ct) {
  switch (appState) {
    case STOP:
      stopState(ct);
      break;

    case STATE_A:
      stateA(ct);
      break;

    case STATE_B:
      stateB(ct);
      break;

    case STATE_C:
      stateC(ct);
      break;

    case STATE_LONG_PRESS:
      stateLongPress(ct);
      break;
  }
}

#pragma endregion

#pragma region Etats

void stopState(unsigned long ct) {
  static bool firstTime = true;

  if (firstTime) {
    // Description :
    // STOP garde les 3 DELs eteintes.
    // Un clic court avance vers STATE_A.
    // Un long appui lance STATE_LONG_PRESS.
    // Les commandes serie 1, 2 et 3 vont directement aux etats A, B et C.
    allLedsOff();
    Serial.println("Etat : STOP");

    firstTime = false;
    return;
  }

  bool transitionButton = buttonPressed;
  bool transitionLongPress = buttonLongPressed;
  bool transitionSerialA = serialCommand == '1';
  bool transitionSerialB = serialCommand == '2';
  bool transitionSerialC = serialCommand == '3';

  if (transitionLongPress) {
    buttonLongPressed = false;
    buttonPressed = false;
    serialCommand = '\0';

    firstTime = true;
    appState = STATE_LONG_PRESS;
    return;
  }

  if (transitionButton || transitionSerialA) {
    buttonPressed = false;
    serialCommand = '\0';

    firstTime = true;
    appState = STATE_A;
    return;
  }

  if (transitionSerialB) {
    serialCommand = '\0';

    firstTime = true;
    appState = STATE_B;
    return;
  }

  if (transitionSerialC) {
    serialCommand = '\0';

    firstTime = true;
    appState = STATE_C;
    return;
  }

  if (serialCommand == '0') {
    serialCommand = '\0';
  }
}

void stateA(unsigned long ct) {
  static bool firstTime = true;
  static unsigned long lastTime = 0;
  static bool ledState = LOW;

  const unsigned long rate = 500;

  if (firstTime) {
    // Description :
    // STATE_A fait clignoter la DEL 1 lentement.
    //
    // Cas possibles pour l'examen :
    // - DEL 1 allumee fixe : digitalWrite(led1Pin, HIGH);
    // - Clignotement : utiliser lastTime, rate et ledState.
    // - Minuterie : creer exitTime = ct + 3000 en entree, puis tester ct > exitTime.
    // - Sequence : allumer led1, puis led2, puis led3 selon un compteur.
    allLedsOff();

    ledState = LOW;
    lastTime = ct;

    Serial.println("Etat : STATE_A");

    firstTime = false;
    return;
  }

  if (ct - lastTime >= rate) {
    lastTime = ct;

    ledState = !ledState;
    digitalWrite(led1Pin, ledState);
  }

  bool transitionButton = buttonPressed;
  bool transitionSerialStop = serialCommand == '0';
  bool transitionSerialB = serialCommand == '2';
  bool transitionSerialC = serialCommand == '3';

  if (buttonLongPressed) {
    buttonLongPressed = false;
  }

  if (transitionButton) {
    buttonPressed = false;
    serialCommand = '\0';

    digitalWrite(led1Pin, LOW);

    firstTime = true;
    appState = STATE_B;
    return;
  }

  if (transitionSerialStop) {
    serialCommand = '\0';

    digitalWrite(led1Pin, LOW);

    firstTime = true;
    appState = STOP;
    return;
  }

  if (transitionSerialB) {
    serialCommand = '\0';

    digitalWrite(led1Pin, LOW);

    firstTime = true;
    appState = STATE_B;
    return;
  }

  if (transitionSerialC) {
    serialCommand = '\0';

    digitalWrite(led1Pin, LOW);

    firstTime = true;
    appState = STATE_C;
    return;
  }

  if (serialCommand == '1') {
    serialCommand = '\0';
  }
}

void stateB(unsigned long ct) {
  static bool firstTime = true;
  static unsigned long lastTime = 0;
  static bool ledState = LOW;

  const unsigned long rate = 300;

  if (firstTime) {
    // Description :
    // STATE_B fait clignoter la DEL 2 plus rapidement.
    //
    // Cas possibles pour l'examen :
    // - DEL 2 allumee fixe pendant que l'etat est actif.
    // - Clignotement rapide avec un rate plus petit.
    // - Minuterie de sortie vers STATE_C apres quelques secondes.
    // - Commande serie qui force le retour a STOP.
    allLedsOff();

    ledState = LOW;
    lastTime = ct;

    Serial.println("Etat : STATE_B");

    firstTime = false;
    return;
  }

  if (ct - lastTime >= rate) {
    lastTime = ct;

    ledState = !ledState;
    digitalWrite(led2Pin, ledState);
  }

  bool transitionButton = buttonPressed;
  bool transitionSerialStop = serialCommand == '0';
  bool transitionSerialA = serialCommand == '1';
  bool transitionSerialC = serialCommand == '3';

  if (buttonLongPressed) {
    buttonLongPressed = false;
  }

  if (transitionButton) {
    buttonPressed = false;
    serialCommand = '\0';

    digitalWrite(led2Pin, LOW);

    firstTime = true;
    appState = STATE_C;
    return;
  }

  if (transitionSerialStop) {
    serialCommand = '\0';

    digitalWrite(led2Pin, LOW);

    firstTime = true;
    appState = STOP;
    return;
  }

  if (transitionSerialA) {
    serialCommand = '\0';

    digitalWrite(led2Pin, LOW);

    firstTime = true;
    appState = STATE_A;
    return;
  }

  if (transitionSerialC) {
    serialCommand = '\0';

    digitalWrite(led2Pin, LOW);

    firstTime = true;
    appState = STATE_C;
    return;
  }

  if (serialCommand == '2') {
    serialCommand = '\0';
  }
}

void stateC(unsigned long ct) {
  static bool firstTime = true;
  static unsigned long lastTime = 0;
  static bool ledState = LOW;

  const unsigned long rate = 150;

  if (firstTime) {
    // Description :
    // STATE_C fait clignoter la DEL 3 tres rapidement.
    //
    // Cas possibles pour l'examen :
    // - DEL 3 allumee fixe.
    // - Clignotement tres rapide.
    // - Sequence inverse : led3, led2, led1.
    // - Minuterie qui retourne automatiquement a STOP.
    allLedsOff();

    ledState = LOW;
    lastTime = ct;

    Serial.println("Etat : STATE_C");

    firstTime = false;
    return;
  }

  if (ct - lastTime >= rate) {
    lastTime = ct;

    ledState = !ledState;
    digitalWrite(led3Pin, ledState);
  }

  bool transitionButton = buttonPressed;
  bool transitionSerialStop = serialCommand == '0';
  bool transitionSerialA = serialCommand == '1';
  bool transitionSerialB = serialCommand == '2';

  if (buttonLongPressed) {
    buttonLongPressed = false;
  }

  if (transitionButton || transitionSerialStop) {
    buttonPressed = false;
    serialCommand = '\0';

    digitalWrite(led3Pin, LOW);

    firstTime = true;
    appState = STOP;
    return;
  }

  if (transitionSerialA) {
    serialCommand = '\0';

    digitalWrite(led3Pin, LOW);

    firstTime = true;
    appState = STATE_A;
    return;
  }

  if (transitionSerialB) {
    serialCommand = '\0';

    digitalWrite(led3Pin, LOW);

    firstTime = true;
    appState = STATE_B;
    return;
  }

  if (serialCommand == '3') {
    serialCommand = '\0';
  }
}

void stateLongPress(unsigned long ct) {
  static bool firstTime = true;
  static unsigned long lastTime = 0;
  static int brightness = 0;

  const unsigned long rate = 25;
  const int step = 5;

  if (firstTime) {
    // Description :
    // STATE_LONG_PRESS est accessible avec un long appui dans STOP.
    // Les 3 DELs s'allument graduellement avec analogWrite.
    //
    // Important :
    // Pour un vrai effet graduel, les DELs doivent etre sur des broches PWM.
    // Sur Arduino Mega, 8, 9 et 10 peuvent faire du PWM.
    // Sur Arduino Uno, utilise plutot 9, 10 et 11.
    allLedsOff();

    brightness = 0;
    lastTime = ct;

    Serial.println("Etat : STATE_LONG_PRESS");
    Serial.println("Description : les 3 DELs s'allument graduellement");

    firstTime = false;
    return;
  }

  if (ct - lastTime >= rate && brightness < 255) {
    lastTime = ct;

    brightness += step;
    if (brightness > 255) {
      brightness = 255;
    }

    analogWrite(led1Pin, brightness);
    analogWrite(led2Pin, brightness);
    analogWrite(led3Pin, brightness);
  }

  bool transitionButton = buttonPressed;
  bool transitionSerialStop = serialCommand == '0';

  if (buttonLongPressed) {
    buttonLongPressed = false;
  }

  if (transitionButton || transitionSerialStop) {
    buttonPressed = false;
    serialCommand = '\0';

    allLedsOff();

    firstTime = true;
    appState = STOP;
    return;
  }

  if (serialCommand != '\0') {
    serialCommand = '\0';
  }
}

#pragma endregion

#pragma region Outils

void allLedsOff() {
  digitalWrite(led1Pin, LOW);
  digitalWrite(led2Pin, LOW);
  digitalWrite(led3Pin, LOW);
}

#pragma endregion
