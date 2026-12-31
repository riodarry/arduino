#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

#define BTN_PIN 2
#define X_PIN A2
#define Y_PIN A1

const int led = 8;
const int thermistance = A0;
const String nomFamille = "NGUEUDAM";

const unsigned long numeroEtudiant = 2409626;
const int deuxDerniersChiffres = 26;

const int temperatureOn = 25;
const int temperatureOff = 24;

const int valeurMinAnalogique = 0;
const int valeurMaxAnalogique = 1023;

const int lcdColonnes = 16;
const int lcdLignes = 2;

const int ligne0 = 0;
const int ligne1 = 1;

const int colonneNom = 0;
const int colonneCaractereGauche = 0;
const int colonneCaractereDroite = 13;
const int colonneNombreDroite = 14;

const unsigned long dureeDemarrage = 3000;
const unsigned long delaiAffichage = 100;
const unsigned long delaiSerie = 100;
const unsigned long delaiDebounce = 50;
const unsigned long delaiPosition = 100;

const float positionMin = -100.0;
const float positionMax = 100.0;
const float vitesseMax = 10.0;

const float vitesseMinZoneMorte = 1.0;

const int multiplicateurVitesse = 100;

const int valeurInvalideTemp = -999;
const int valeurInvalidePosition = -9999;

const int caracterePersoGauche = 0;
const int caracterePersoDroite = 1;
const int caracterePersoDegre = 2;

const int colonneTempValeur = 6;
const int colonnePositionValeur = 4;

const float temperatureMinAffichage = 0.0;
const float temperatureMaxAffichage = 50.0;

unsigned long tempsActuel = 0;

float positionX = 0.0;
float positionY = 0.0;

bool climAllumee = false;

int derniereTemp = valeurInvalideTemp;
bool dernierClim = false;
int dernierX = valeurInvalidePosition;
int dernierY = valeurInvalidePosition;

byte customChar1[8] = {
  B11100,
  B00100,
  B11100,
  B10000,
  B11101,
  B00111,
  B00100,
  B00100
};

byte customChar2[8] = {
  0b01110,
  0b11011,
  0b10001,
  0b10001,
  0b10001,
  0b10001,
  0b11111,
  0b11111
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

  lcd.createChar(caracterePersoGauche, customChar1);
  lcd.createChar(caracterePersoDroite, customChar2);
  lcd.createChar(caracterePersoDegre, customDegre);

  while (millis() - debut < dureeDemarrage) {
    lcd.setCursor(colonneNom, ligne0);
    lcd.print("                ");
    lcd.setCursor(colonneNom, ligne0);
    lcd.print(nomFamille);

    lcd.setCursor(colonneCaractereGauche, ligne1);
    lcd.write(caracterePersoDroite);

    lcd.setCursor(colonneCaractereDroite, ligne1);
    lcd.write(caracterePersoGauche);

    lcd.setCursor(colonneNombreDroite, ligne1);
    lcd.print(deuxDerniersChiffres);
  }

  lcd.clear();
}

float lireTemperature() {
  int valeurBrute = analogRead(thermistance);

  float temperature = map(
    valeurBrute,
    valeurMinAnalogique,
    valeurMaxAnalogique,
    (long)temperatureMinAffichage,
    (long)temperatureMaxAffichage);

  return temperature;
}

void gererClimatisation(float temperature) {
  if (temperature > temperatureOn) {
    climAllumee = true;
  } else if (temperature < temperatureOff) {
    climAllumee = false;
  }

  digitalWrite(led, climAllumee);
}

void afficherPageTemperature() {
  static unsigned long dernierAffichage = 0;

  if (tempsActuel - dernierAffichage >= delaiAffichage) {
    dernierAffichage = tempsActuel;

    float temperature = lireTemperature();
    gererClimatisation(temperature);

    int tempInt = (int)temperature;

    if (tempInt != derniereTemp) {
      derniereTemp = tempInt;

      lcd.setCursor(colonneNom, ligne0);
      lcd.print("Temp:        ");
      lcd.setCursor(colonneTempValeur, ligne0);
      lcd.print(tempInt);
      lcd.write(caracterePersoDegre);
      lcd.print("C");
    }

    if (climAllumee != dernierClim) {
      dernierClim = climAllumee;

      lcd.setCursor(colonneNom, ligne1);
      lcd.print("AC : ");

      if (climAllumee) {
        lcd.print("ON ");
      } else {
        lcd.print("OFF");
      }
    }
  }
}

void mettreAJourPosition() {
  static unsigned long dernierTemps = 0;

  if (tempsActuel - dernierTemps < delaiPosition) {
    return;
  }

  float deltaT = (tempsActuel - dernierTemps) / 1000.0;
  dernierTemps = tempsActuel;

  int valeurX = analogRead(X_PIN);
  int valeurY = analogRead(Y_PIN);

  float vitX = map(valeurX,valeurMinAnalogique,valeurMaxAnalogique,(-vitesseMax * multiplicateurVitesse),(vitesseMax * multiplicateurVitesse))
               / multiplicateurVitesse;

  float vitY = map( valeurY,valeurMinAnalogique,valeurMaxAnalogique,(-vitesseMax * multiplicateurVitesse),(vitesseMax * multiplicateurVitesse)) / multiplicateurVitesse;

  if (abs(vitX) < vitesseMinZoneMorte) {
    vitX = 0.0;
  }

  if (abs(vitY) < vitesseMinZoneMorte) {
    vitY = 0.0;
  }

  positionX += vitX * deltaT;
  positionY += vitY * deltaT;

  if (positionX < positionMin) {
    positionX = positionMin;
  }

  if (positionX > positionMax) {
    positionX = positionMax;
  }

  if (positionY < positionMin) {
    positionY = positionMin;
  }

  if (positionY > positionMax) {
    positionY = positionMax;
  }
}

void afficherPagePosition() {
  static unsigned long dernierAffichage = 0;

  if (tempsActuel - dernierAffichage >= delaiAffichage) {
    dernierAffichage = tempsActuel;

    int px = positionX;
    int py = positionY;

    if (px != dernierX) {
      dernierX = px;

      lcd.setCursor(colonneNom, ligne0);
      lcd.print("X :      ");
      lcd.setCursor(colonnePositionValeur, ligne0);
      lcd.print(px);
    }

    if (py != dernierY) {
      dernierY = py;

      lcd.setCursor(colonneNom, ligne1);
      lcd.print("Y :      ");
      lcd.setCursor(colonnePositionValeur, ligne1);
      lcd.print(py);
    }
  }
}

bool boutonAppuye(unsigned long now) {
  static int etatPrecedent = 0;
  static unsigned long dernierTemps = 0;

  int etatPresent = !digitalRead(BTN_PIN);

  if (now - dernierTemps < delaiDebounce) {
    return false;
  }

  if (etatPresent != etatPrecedent) {
    dernierTemps = now;
    etatPrecedent = etatPresent;

    if (etatPresent == 1) {
      return true;
    }
  }

  return false;
}

void affichageSerie() {
  static unsigned long dernierEnvoi = 0;

  if (tempsActuel - dernierEnvoi >= delaiSerie) {
    dernierEnvoi = tempsActuel;

    int valX = analogRead(X_PIN);
    int valY = analogRead(Y_PIN);
    int valSys = 0;

    if (climAllumee) {
      valSys = 1;
    } else {
      valSys = 0;
    }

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

  lcd.setCursor(colonneNom, ligne0);
  lcd.print("Temp:        ");
  lcd.setCursor(colonneNom, ligne1);
  lcd.print("AC : OFF");
}

void loop() {
  tempsActuel = millis();

  static bool pageTemperature = true;

  mettreAJourPosition();

  if (boutonAppuye(tempsActuel)) {
    pageTemperature = !pageTemperature;

    lcd.clear();
    derniereTemp = valeurInvalideTemp;
    dernierClim = !climAllumee;
    dernierX = valeurInvalidePosition;
    dernierY = valeurInvalidePosition;
  }

  if (pageTemperature) {
    afficherPageTemperature();
  } else {
    afficherPagePosition();
  }

  affichageSerie();
}