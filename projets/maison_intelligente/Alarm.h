
#ifndef ALARM_H
#define ALARM_H

enum AlarmState { OFF, WATCHING, ON, TESTING };

class Alarm {
public:
  Alarm(int rPin, int gPin, int bPin, int buzzerPin, float* distancePtr);
  void update();
  void setColourA(int r, int g, int b);
  void setColourB(int r, int g, int b);
  void setVariationTiming(unsigned long ms);
  void setDistance(float d);
  void setTimeout(unsigned long ms);
  void turnOn();
  void turnOff();
  void test();
  AlarmState getState() const;

private:
  void _setRGB(int r, int g, int b);
  void _turnOff();
  void _offState();
  void _watchState();
  void _onState();
  void _testingState();

  int _rPin, _gPin, _bPin, _buzzerPin;
  float* _distance;
  int _colA[3], _colB[3];
  bool _currentColor = false;
  unsigned long _lastUpdate = 0;
  unsigned long _currentTime = 0;
  unsigned long _testStartTime = 0;
  unsigned long _lastDetectedTime = 0;
  unsigned long _variationRate = 0;
  unsigned long _timeoutDelay = 0;
  float _distanceTrigger = 0;
  bool _turnOnFlag = false;
  bool _turnOffFlag = false;
  AlarmState _state = OFF;
};

#endif
