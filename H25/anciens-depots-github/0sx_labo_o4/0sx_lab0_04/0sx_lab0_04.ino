#include <HCSR04.h>
#include <AccelStepper.h>
#include <LCD_I2C.h>
#include <string.h>

// ---- Déclarations des objets externes ----
LCD_I2C lcd(0x27, 20, 21); // Initialisation de l'écran LCD I2C (adresse 0x27, SDA = 20, SCL = 21)
HCSR04 capteurDistance(8, 9); // Initialisation du capteur de distance HC-SR04 (Trig = pin 8, Echo = pin 9)

// ---- Déclarations des constantes ----
#define MOTOR_INTERFACE_TYPE 4
#define IN_1 6
#define IN_2 5
#define IN_3 4
#define IN_4 3

// ---- Déclarations des variables globales ----

// --- Énumération des états de la porte ---
enum EtatPorte { FERMEE, OUVERTURE, OUVERTE, FERMETURE };

// --- Variables liées au système de la porte ---
const String numeroEtudiant = "    2409626";  // Numéro d'étudiant pour affichage
const String unite = " degres";               // Unité pour l'angle (degré)
const int positionOuverte = 1024;             // Position maximale pour ouvrir la porte (équivalent à 180°)
const int positionFermee = 0;                 // Position fermée de la porte
EtatPorte etatPorte = FERMEE;                 // Variable d'état de la porte (ouverte, fermée, etc.)

// --- Variables liées à la distance ---
int distanceActuelle = 0;       // Variable pour stocker la distance actuelle mesurée par le capteur
int ancienneDistance = 0;       // Variable pour stocker la distance précédente pour comparaison
const int distanceSeuilOuverture = 30;   // Seuil de distance pour ouvrir la porte
const int distanceSeuilFermeture = 60;   // Seuil de distance pour fermer la porte

// --- Variables temporaires liées au timing ---
unsigned long dernierTemps = millis();         // Pour le suivi du temps (debounce)
unsigned long dernierTempsMAJ = millis();     // Pour la mise à jour de l'affichage LCD toutes les 100ms

// --- Paramètres du moteur ---
AccelStepper moteur(MOTOR_INTERFACE_TYPE, IN_1, IN_3, IN_2, IN_4); // Initialisation du moteur pas-à-pas

// --- Paramètres du moteur pour vitesse et accélération ---
const int vitesseMax = 4000;  // Vitesse maximale du moteur (en pas par seconde)
const int acceleration = 2000; // Accélération du moteur (en pas par seconde^2)

void setup()
{
    // Initialisation des composants
    Serial.begin(9600);    // Initialisation de la communication série
    lcd.begin();           // Initialisation de l'écran LCD
    lcd.backlight();       // Allumer le rétro-éclairage de l'écran LCD

    // Configuration du moteur
    moteur.setMaxSpeed(vitesseMax);     // Définir la vitesse maximale du moteur
    moteur.setAcceleration(acceleration);  // Définir l'accélération du moteur
    moteur.setSpeed(vitesseMax);       // Définir la vitesse initiale du moteur
    moteur.moveTo(positionFermee);     // Déplacer le moteur à la position fermée de la porte

    demarrage();                      // Affichage de démarrage sur l'écran LCD
    delay(2000);                       // Attente de 2 secondes avant de commencer
    lcd.clear();                       // Effacer l'écran LCD
}

void loop()
{
    // Mise à jour de l'affichage LCD toutes les 100 ms
    if (millis() - dernierTempsMAJ > 100)
    {
        dernierTempsMAJ = millis();

        // Lecture de la distance toutes les 50 ms
        if (millis() - dernierTemps > 50)
        {
            dernierTemps = millis();
            distanceActuelle = lireDistance();
            Serial.print("Distance : ");
            Serial.print(distanceActuelle);
            Serial.println(" cm");
        }

        // Si la distance a changé, on efface l'ancienne valeur à l'écran
        if (ancienneDistance != distanceActuelle)
        {
            ancienneDistance = distanceActuelle;
            lcd.setCursor(9, 0);
            lcd.print("         ");
        }

        // Affichage de la distance sur l'écran LCD
        lcd.setCursor(0, 0);
        lcd.print("Dist  :");
        lcd.setCursor(9, 0);
        lcd.print(String(distanceActuelle) + " cm");
    }

    // Machine à états : contrôle de la porte
    switch (etatPorte)
    {
        case FERMEE:
            if (distanceActuelle <= distanceSeuilOuverture && distanceActuelle >= 5)
            {
                etatPorte = OUVERTURE;
                moteur.moveTo(positionOuverte); // Déplacer la porte jusqu'à 180°
                Serial.println("Ouverture rapide de la porte...");
            }
            lcd.setCursor(0, 1);
            lcd.print("Porte : Fermee  ");
            break;

        case OUVERTURE:
            if (moteur.distanceToGo() == 0)
            {
                etatPorte = OUVERTE;
                Serial.println("Porte totalement ouverte.");
            }
            else
            {
                // Utilisation de map pour convertir la position en angle (0° à 180°)
                float angle = map(moteur.currentPosition(), positionFermee, positionOuverte, 0, 180);
                Serial.print("Angle d'ouverture : ");
                Serial.print(angle);
                Serial.println(" degres");

                lcd.setCursor(0, 1);
                lcd.print("Angle : ");
                lcd.print(angle);
                lcd.print((char)223); // Symbole degré
                lcd.print("   ");
            }
            break;

        case OUVERTE:
            if (distanceActuelle > distanceSeuilFermeture)
            {
                etatPorte = FERMETURE;
                moteur.moveTo(positionFermee); // Déplacer la porte jusqu'à 0° (fermeture)
                Serial.println("Fermeture rapide de la porte...");
            }
            lcd.setCursor(0, 1);
            lcd.print("Porte : Ouverte ");
            break;

        case FERMETURE:
            if (moteur.distanceToGo() == 0)
            {
                etatPorte = FERMEE;
                Serial.println("Porte totalement fermee.");
            }
            else
            {
                // Utilisation de map pour convertir la position en angle (0° à 180°)
                float angle = map(moteur.currentPosition(), positionFermee, positionOuverte, 0, 180);
                Serial.print("Angle de fermeture : ");
                Serial.print(angle);
                Serial.println(" degres");

                lcd.setCursor(0, 1);
                lcd.print("Angle : ");
                lcd.print(angle);
                lcd.print((char)223);
                lcd.print("   ");
            }
            break;
    }

    moteur.run(); // Nécessaire pour faire tourner le moteur
}

// Fonction d’affichage de démarrage
void demarrage()
{
    lcd.print(numeroEtudiant);
    lcd.setCursor(4, 1);
    lcd.print(" LAB 4A ");
}

// Fonction pour lire la distance via le capteur
int lireDistance()
{
    return capteurDistance.dist();
}
