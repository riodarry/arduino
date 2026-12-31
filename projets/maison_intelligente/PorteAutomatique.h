
#ifndef PORTE_AUTOMATIQUE_H
#define PORTE_AUTOMATIQUE_H

#include <AccelStepper.h>

enum EtatPorte { FERMEE, EN_OUVERTURE, OUVERTE, EN_FERMETURE };

class PorteAutomatique {
public:
  PorteAutomatique(int p1, int p2, int p3, int p4, float& distance);
  void update();
  void setAngleOuvert(float angle);
  void setAngleFerme(float angle);
  void setPasParTour(int steps);
  void setDistanceOuverture(float distance);
  void setDistanceFermeture(float distance);
  const char* getEtatTexte() const;
  float getAngle() const;

private:
  void _mettreAJourEtat();
  void _ouvrir();
  void _fermer();
  void _ouvertState();
  void _fermeState();
  void _ouvertureState();
  void _fermetureState();
  long _angleEnSteps(float angle) const;

  AccelStepper _stepper;
  float& _distance;
  float _angleOuvert = 170;
  float _angleFerme = 10;
  float _distanceOuverture = 20;
  float _distanceFermeture = 30;
  int _stepsPerRev = 200;
  EtatPorte _etat = FERMEE;
  unsigned long _currentTime = 0;
};

#endif
