#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

#define BTN_PIN 2
#define X_PIN A2
#define Y_PIN A1

const int led = 8;
const int thermistance = A0;
const String nomFamille = "NGUEUDAM";

const int maxAnalog = 1023;
const int minAnalog = 0;
const int milieuAnalog = maxAnalog / 2;

const unsigned long numeroEtudiant = 2409626;
const int deuxDerniersChiffres = 26;

const int temperatureOn = 25;
const int temperatureOff = 24;

const float positionMin = -100.0;
const float positionMax = 100.0;
const float vitesseMax = 10.0; // cm/s

unsigned long tempsActuel = 0;

// CORRECTION 2 : positions en float pour le calcul avec deltaT
float positionX = 0.0;
float positionY = 0.0;

bool climAllumee = false;

// Caches pour anti-scintillement LCD
float derniereTemp  = -999.0;
bool dernierClim    = false;
int dernierX        = -9999;
int dernierY        = -9999;

byte customChar1[8] = {  // chiffre "2"
  0b01110,
  0b10001,
  0b00001,
  0b00110,
  0b01000,
  0b10000,
  0b11111,
  0b00000
};

byte customChar2[8] = {  // chiffre "6"
  0b00110,
  0b01000,
  0b10000,
  0b11110,
  0b10001,
  0b10001,
  0b01110,
  0b00000
};

byte customDegre[8] = {
  0b01110,
  0b10001,
  0b10001,
  0b01110,
  0b00000,
  0b00000,
  0b00000,
  0b00000
};

void affichageDemarrage() {

  unsigned long debut = millis();

  lcd.init();
  lcd.backlight();

  lcd.createChar(0, customChar1);
  lcd.createChar(1, customChar2);
  lcd.createChar(2, customDegre);

  while (millis() - debut < 3000) {

    lcd.setCursor(0, 0);
    lcd.print("                ");
    lcd.setCursor(0, 0);
    lcd.print(nomFamille);

    lcd.setCursor(0, 1);
    lcd.write(1);

    lcd.setCursor(13, 1);
    lcd.write(0);

    lcd.setCursor(14, 1);
    lcd.print(deuxDerniersChiffres);
  }

  lcd.clear();
}

// CORRECTION 1 : map inversé — thermistor NTC donne valeur basse quand chaud
// (résistance baisse → tension diviseur monte → valeur analogique monte)
// map(0→1023) vers (50→0) : 0 analogique = 50°C, 1023 analogique = 0°C
float lireTemperature() {

  int valeurBrute = analogRead(thermistance);

  // Conversion float précise : évite la perte de décimale de map()
  float temperature = 50.0 - (valeurBrute * 50.0 / 1023.0);

  return temperature;
}

void gererClimatisation(float temperature) {

  if (temperature > temperatureOn) {
    climAllumee = true;
  }

  else if (temperature < temperatureOff) {
    climAllumee = false;
  }

  digitalWrite(led, climAllumee);
}

// Anti-scintillement : on ne réécrit que les valeurs qui changent
void afficherPageTemperature() {

  static unsigned long dernierAffichage = 0;

  if (tempsActuel - dernierAffichage >= 100) {

    dernierAffichage = tempsActuel;

    float temperature = lireTemperature();
    gererClimatisation(temperature);

    int tempInt = (int)(temperature * 10); //×10 pour détecter changement au 0.1°C

    if (tempInt != (int)(derniereTemp * 10)) {
      derniereTemp = temperature;

      lcd.setCursor(0, 0);
      lcd.print("Temp:        ");
      lcd.setCursor(6, 0);
      lcd.print(temperature, 1);
      lcd.write(2);
      lcd.print("C");
    }

    if (climAllumee != dernierClim) {
      dernierClim = climAllumee;

      lcd.setCursor(0, 1);
      lcd.print("AC : ");
      lcd.print(climAllumee ? "ON " : "OFF");
    }
  }
}

// CORRECTION 2 : algorithme deltaT conforme à l'énoncé (annexe)
// La position avance proportionnellement au temps réel écoulé
void mettreAJourPosition() {

  static unsigned long dernierTemps = 0;

  // Taux de mise à jour : 100 ms (10 fois/sec, cohérent avec l'affichage)
  const unsigned long taux = 100;

  if (tempsActuel - dernierTemps < taux) return;

  float deltaT = (tempsActuel - dernierTemps) / 1000.0; // en secondes
  dernierTemps = tempsActuel;

  int valeurX = analogRead(X_PIN);
  int valeurY = analogRead(Y_PIN);

  // map analogique → vitesse entre -vitesseMax et +vitesseMax cm/s
  float vitX = map(valeurX, 0, 1023, -vitesseMax * 100, vitesseMax * 100) / 100.0;
  float vitY = map(valeurY, 0, 1023, -vitesseMax * 100, vitesseMax * 100) / 100.0;

  // Zone morte au centre du joystick (évite dérive si joystick non parfaitement centré)
  if (abs(vitX) < 1.0) vitX = 0.0;
  if (abs(vitY) < 1.0) vitY = 0.0;

  positionX += vitX * deltaT;
  positionY += vitY * deltaT;

  // Clamping
  if (positionX < positionMin) positionX = positionMin;
  if (positionX > positionMax) positionX = positionMax;

  if (positionY < positionMin) positionY = positionMin;
  if (positionY > positionMax) positionY = positionMax;
}

// Anti-scintillement : on ne réécrit que les valeurs qui changent
void afficherPagePosition() {

  static unsigned long dernierAffichage = 0;

  if (tempsActuel - dernierAffichage >= 100) {

    dernierAffichage = tempsActuel;

    int px = (int)positionX;
    int py = (int)positionY;

    if (px != dernierX) {
      dernierX = px;

      lcd.setCursor(0, 0);
      lcd.print("X :      ");
      lcd.setCursor(4, 0);
      lcd.print(px);
    }

    if (py != dernierY) {
      dernierY = py;

      lcd.setCursor(0, 1);
      lcd.print("Y :      ");
      lcd.setCursor(4, 1);
      lcd.print(py);
    }
  }
}

bool boutonAppuye(unsigned long now) {

  static int etatPrecedent = 0;
  static unsigned long dernierTemps = 0;

  const int debounce = 50;

  int etatPresent = !digitalRead(BTN_PIN);

  if (now - dernierTemps < debounce) return false;

  if (etatPresent != etatPrecedent) {

    dernierTemps = now;
    etatPrecedent = etatPresent;

    if (etatPresent == 1) return true;
  }

  return false;
}

// CORRECTION 3 : suppression du Serial.print de debug qui polluait la trame série
void affichageSerie() {

  static unsigned long dernierEnvoi = 0;

  if (tempsActuel - dernierEnvoi >= 100) {

    dernierEnvoi = tempsActuel;

    int valX = analogRead(X_PIN);
    int valY = analogRead(Y_PIN);

    int valSys = climAllumee ? 1 : 0;

    Serial.print("etd:");
    Serial.print(numeroEtudiant);
    Serial.print(",x:");
    Serial.print(valX);
    Serial.print(",y:");
    Serial.print(valY);
    Serial.print(",sys:");
    Serial.println(valSys);
  }
}

void setup() {

  pinMode(led, OUTPUT);
  pinMode(BTN_PIN, INPUT_PULLUP);

  Serial.begin(115200);

  affichageDemarrage();

  // Affichage initial propre après le démarrage
  lcd.setCursor(0, 0);
  lcd.print("Temp:        ");
  lcd.setCursor(0, 1);
  lcd.print("AC : OFF");
}

void loop() {

  tempsActuel = millis();

  static bool pageTemperature = true;

  // Position toujours mise à jour, même sur la page température
  mettreAJourPosition();

  if (boutonAppuye(tempsActuel)) {

    pageTemperature = !pageTemperature;

    // Reset des caches → force rafraîchissement complet de la nouvelle page
    lcd.clear();
    derniereTemp = -999;
    dernierClim  = !climAllumee;
    dernierX     = -9999;
    dernierY     = -9999;
  }

  if (pageTemperature) afficherPageTemperature();
  else afficherPagePosition();

  affichageSerie();
}
