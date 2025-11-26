#ifndef STRINGCONTROLLER_H
#define STRINGCONTROLLER_H

#include <AccelStepper.h>
#include <Bounce2.h>
#include <Adafruit_PWMServoDriver.h>
#include "settings.h"

// États pour la machine à états du servo
enum ServoState {
  SERVO_IDLE,           // Au repos
  SERVO_WAITING_FINGER, // Attente que le doigt appuie
  SERVO_READY_PLUCK     // Prêt à gratter
};

class StringController {
public:
  int stringIndex;
  const StringMapping* mapping;
  AccelStepper stepper;
  Bounce endStop;
  Adafruit_PWMServoDriver* pca;

  int currentFret;      // Indice du fret actuel (0 = corde à vide)
  int currentNote;      // Note MIDI actuellement jouée (-1 si libre)
  byte currentVelocity; // Vélocité de la note actuelle (pour modulation)
  bool isMoving;
  bool fingerPressed;
  bool pluckToggle;     // État du toggle pour alternance du grattage (par instance!)
  bool homingFailed;    // Indique si le homing a échoué

  // Machine à états pour le timing servo
  ServoState servoState;
  unsigned long fingerPressedTime;  // Timestamp quand le doigt a été pressé

  // Constructeur
  StringController(int index, const StringMapping* map, Adafruit_PWMServoDriver* pcaDriver)
    : stringIndex(index),
      mapping(map),
      stepper(AccelStepper::DRIVER, map->pinStep, map->pinDir),
      pca(pcaDriver),
      currentFret(0),
      currentNote(-1),
      currentVelocity(0),
      isMoving(false),
      fingerPressed(false),
      pluckToggle(false),
      homingFailed(false),
      servoState(SERVO_IDLE),
      fingerPressedTime(0)
  {
    // Appliquer les réglages pour le moteur
    stepper.setMaxSpeed(MAX_SPEED);
    stepper.setAcceleration(ACCELERATION);

    // Inverser le sens si nécessaire
    if (mapping->reverseDirection) {
      stepper.setPinsInverted(true, false, false);
    }

    // Configuration de l'endstop via Bounce2
    endStop.attach(mapping->pinEndStop, INPUT_PULLUP);
    endStop.interval(5);
  }

  // Procédure de homing via l'endstop avec timeout
  // Retourne true si succès, false si timeout
  bool initialize() {
    DEBUG_PRINT("String ");
    DEBUG_PRINT(stringIndex);
    DEBUG_PRINTLN(": Démarrage homing...");

    unsigned long startTime = millis();

    while (digitalRead(mapping->pinEndStop) == HIGH) {
      // Vérifier le timeout
      if (millis() - startTime > HOMING_TIMEOUT_MS) {
        DEBUG_PRINT("String ");
        DEBUG_PRINT(stringIndex);
        DEBUG_PRINTLN(": ERREUR - Timeout homing!");
        homingFailed = true;
        return false;
      }

      stepper.move(-1);
      stepper.run();
    }

    stepper.setCurrentPosition(0);
    currentFret = 0;
    homingFailed = false;

    // Positionner les servos en position initiale
    pca->setPWM(mapping->servoFingerPin, 0, angleToPWM(mapping->angleServoFingerOpen));
    pca->setPWM(mapping->servoPluckPin, 0, angleToPWM(mapping->angleServoPluck));

    DEBUG_PRINT("String ");
    DEBUG_PRINT(stringIndex);
    DEBUG_PRINTLN(": Homing OK");

    return true;
  }

  // Vérifie si la note est jouable sur cette corde
  bool canPlay(byte note) {
    if (homingFailed) return false;  // Ne pas jouer si homing échoué
    return (note >= mapping->firstNote && note < mapping->firstNote + mapping->fretNbr);
  }

  // Vérifie si cette corde joue la note donnée
  bool isPlaying(byte note) {
    return (currentNote == (int)note);
  }

  // Calcule la distance (en pas) entre la position actuelle et la position cible du fret
  long distanceToFret(byte note) {
    int fretIndex = note - mapping->firstNote;
    if (fretIndex < 0 || fretIndex >= mapping->fretNbr) return MAX_DISTANCE;

    long targetPos = calculateTargetPosition(fretIndex);
    return abs(targetPos - stepper.currentPosition());
  }

  // Commande pour jouer une note : déplacement vers le fret cible puis action des servos
  void play(byte note, byte velocity = 127) {
    if (homingFailed) return;  // Ne pas jouer si homing échoué

    if (currentNote != -1) {
      stop(); // Si une note est déjà jouée, la stopper
    }

    int fretIndex = note - mapping->firstNote;
    if (fretIndex < 0 || fretIndex >= mapping->fretNbr) return;

    long targetPos = calculateTargetPosition(fretIndex);

    stepper.moveTo(targetPos);
    isMoving = true;
    currentNote = note;
    currentVelocity = velocity;
    servoState = SERVO_IDLE;

    DEBUG_PRINT("String ");
    DEBUG_PRINT(stringIndex);
    DEBUG_PRINT(": Play note ");
    DEBUG_PRINT(note);
    DEBUG_PRINT(" fret ");
    DEBUG_PRINT(fretIndex);
    DEBUG_PRINT(" vel ");
    DEBUG_PRINT(velocity);
    DEBUG_PRINT(" -> pos ");
    DEBUG_PRINTLN(targetPos);
  }

  // Commande d'arrêt : relâche la note en réinitialisant les servos
  void stop() {
    fingerPressed = false;
    servoState = SERVO_IDLE;
    pca->setPWM(mapping->servoFingerPin, 0, angleToPWM(mapping->angleServoFingerOpen));
    pca->setPWM(mapping->servoPluckPin, 0, angleToPWM(mapping->angleServoPluck));
    currentNote = -1;
    currentVelocity = 0;

    DEBUG_PRINT("String ");
    DEBUG_PRINT(stringIndex);
    DEBUG_PRINTLN(": Stop");
  }

  // Méthode à appeler régulièrement pour mettre à jour le déplacement et les actions servo
  void update() {
    if (homingFailed) return;  // Ne rien faire si homing échoué

    // Gérer le déplacement du stepper
    if (isMoving) {
      stepper.run();

      if (stepper.distanceToGo() == 0) {
        // Position cible atteinte
        isMoving = false;

        // Actionner le servo doigt pour appuyer sur la corde
        pca->setPWM(mapping->servoFingerPin, 0, angleToPWM(mapping->angleServoFingerClose));
        fingerPressed = true;
        fingerPressedTime = millis();
        servoState = SERVO_WAITING_FINGER;

        DEBUG_PRINT("String ");
        DEBUG_PRINT(stringIndex);
        DEBUG_PRINTLN(": Position atteinte, doigt pressé");
      }
    }

    // Machine à états pour le timing des servos
    switch (servoState) {
      case SERVO_WAITING_FINGER:
        // Attendre que le doigt ait le temps d'appuyer
        if (millis() - fingerPressedTime >= FINGER_PRESS_DELAY_MS) {
          servoState = SERVO_READY_PLUCK;
          performPluck();
        }
        break;

      case SERVO_READY_PLUCK:
        // Grattage effectué, retour à idle
        servoState = SERVO_IDLE;
        break;

      case SERVO_IDLE:
      default:
        // Rien à faire
        break;
    }
  }

private:
  // Calcule la position cible en pas pour un fret donné
  long calculateTargetPosition(int fretIndex) {
    long targetPos = mapping->homeOffset;

    if (fretIndex > 0) {
      // Lire la position du fret depuis PROGMEM et convertir en pas
      float fretMM = getFretSpacing(fretIndex - 1);
      targetPos += (long)(fretMM * STEPS_PER_MM);
    }

    return targetPos;
  }

  // Effectue le mouvement de grattage
  void performPluck() {
    // Calculer l'angle de grattage avec modulation selon velocity
    // velocity 0-127 → amplitude 50%-100% du SERVO_ANGLE_STRUM
    int amplitudePercent = 50 + (currentVelocity * 50 / 127);
    int strumVariation = (SERVO_ANGLE_STRUM * amplitudePercent) / 100;

    int pluckAngle = mapping->angleServoPluck;
    if (pluckToggle) {
      pluckAngle += strumVariation;
    } else {
      pluckAngle -= strumVariation;
    }

    // Limiter l'angle entre 0 et 180
    pluckAngle = constrain(pluckAngle, 0, 180);

    pca->setPWM(mapping->servoPluckPin, 0, angleToPWM(pluckAngle));
    pluckToggle = !pluckToggle;  // Alterner pour la prochaine fois

    DEBUG_PRINT("String ");
    DEBUG_PRINT(stringIndex);
    DEBUG_PRINT(": Pluck angle=");
    DEBUG_PRINTLN(pluckAngle);
  }

  // Convertit un angle (0–180°) en valeur PWM linéaire entre SERVO_PWM_MIN et SERVO_PWM_MAX
  int angleToPWM(int angle) {
    angle = constrain(angle, 0, 180);  // Sécurité: limiter l'angle
    return SERVO_PWM_MIN + ((SERVO_PWM_MAX - SERVO_PWM_MIN) * angle) / 180;
  }
};

#endif // STRINGCONTROLLER_H
