#include <OneButton.h>

enum AppState
{
  ROUGE,
  JAUNE,
  VERT,
  MAINTENANCE
};

AppState appState = ROUGE;

const int pinLedRouge = 8;
const int pinLedJaune = 9;
const int pinLedVerte = 10;
const int pinBouton = 2;

OneButton bouton(pinBouton, true);

unsigned long currentTime = 0;

bool demandeChangementEtat = false;
bool demandeMaintenance = false;
bool demandeReset = false;

void setup()
{
  Serial.begin(115200);

  pinMode(pinLedRouge, OUTPUT);
  pinMode(pinLedJaune, OUTPUT);
  pinMode(pinLedVerte, OUTPUT);

  bouton.attachClick(clickBouton);
  bouton.attachDoubleClick(doubleClickBouton);
  bouton.attachLongPressStart(longClickBouton);
}

void loop()
{
  currentTime = millis();

  bouton.tick();

  stateManager(currentTime);
}

void clickBouton()
{
  demandeChangementEtat = true;
}

void doubleClickBouton()
{
  demandeReset = true;
}

void longClickBouton()
{
  demandeMaintenance = true;
}

void stateManager(unsigned long ct)
{
  switch (appState)
  {
    case ROUGE:
      rougeState(ct);
      break;

    case JAUNE:
      jauneState(ct);
      break;

    case VERT:
      vertState(ct);
      break;

    case MAINTENANCE:
      maintenanceState(ct);
      break;
  }
}

void rougeState(unsigned long ct)
{
  static bool firstTime = true;

  if (firstTime)
  {
    eteindreToutesLesLeds();
    digitalWrite(pinLedRouge, HIGH);
    Serial.println("Etat : ROUGE");
    firstTime = false;
  }

  if (demandeMaintenance)
  {
    demandeMaintenance = false;
    firstTime = true;
    appState = MAINTENANCE;
  }
  else if (demandeChangementEtat)
  {
    demandeChangementEtat = false;
    firstTime = true;
    appState = JAUNE;
  }
}

void jauneState(unsigned long ct)
{
  static bool firstTime = true;

  if (firstTime)
  {
    eteindreToutesLesLeds();
    digitalWrite(pinLedJaune, HIGH);
    Serial.println("Etat : JAUNE");
    firstTime = false;
  }

  if (demandeMaintenance)
  {
    demandeMaintenance = false;
    firstTime = true;
    appState = MAINTENANCE;
  }
  else if (demandeReset)
  {
    demandeReset = false;
    firstTime = true;
    appState = ROUGE;
  }
  else if (demandeChangementEtat)
  {
    demandeChangementEtat = false;
    firstTime = true;
    appState = VERT;
  }
}

void vertState(unsigned long ct)
{
  static bool firstTime = true;

  if (firstTime)
  {
    eteindreToutesLesLeds();
    digitalWrite(pinLedVerte, HIGH);
    Serial.println("Etat : VERT");
    firstTime = false;
  }

  if (demandeMaintenance)
  {
    demandeMaintenance = false;
    firstTime = true;
    appState = MAINTENANCE;
  }
  else if (demandeReset)
  {
    demandeReset = false;
    firstTime = true;
    appState = ROUGE;
  }
  else if (demandeChangementEtat)
  {
    demandeChangementEtat = false;
    firstTime = true;
    appState = ROUGE;
  }
}

void maintenanceState(unsigned long ct)
{
  static bool firstTime = true;
  static unsigned long lastTime = 0;
  const unsigned long rate = 500;
  static bool ledJauneAllumee = false;

  if (firstTime)
  {
    eteindreToutesLesLeds();
    Serial.println("Etat : MAINTENANCE");
    lastTime = ct;
    ledJauneAllumee = false;
    firstTime = false;
  }

  if (ct - lastTime >= rate)
  {
    lastTime = ct;
    ledJauneAllumee = !ledJauneAllumee;
    digitalWrite(pinLedJaune, ledJauneAllumee);
  }

  if (demandeReset)
  {
    demandeReset = false;
    firstTime = true;
    appState = ROUGE;
  }
  else if (demandeChangementEtat)
  {
    demandeChangementEtat = false;
    firstTime = true;
    appState = ROUGE;
  }
}

void eteindreToutesLesLeds()
{
  digitalWrite(pinLedRouge, LOW);
  digitalWrite(pinLedJaune, LOW);
  digitalWrite(pinLedVerte, LOW);
}