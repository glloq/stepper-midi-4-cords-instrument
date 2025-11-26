#include <Wire.h>
#include "instrument.h"

// Buffer fixe pour éviter la fragmentation mémoire (pas de String dynamique)
const int CMD_BUFFER_SIZE = 32;
char cmdBuffer[CMD_BUFFER_SIZE];
int cmdIndex = 0;

Instrument instrument;

void setup() {
  Serial.begin(115200);  // Communication avec l'Arduino Leonardo

  DEBUG_PRINTLN("=== Démarrage 4CordsStepperMIDI ===");
  DEBUG_PRINTLN("Attente initialisation...");

  delay(500);  // Petit délai pour stabilisation

  int initCount = instrument.initialize();

  if (initCount == 0) {
    DEBUG_PRINTLN("ERREUR CRITIQUE: Aucune corde initialisée!");
  } else if (initCount < NUM_STRINGS) {
    DEBUG_PRINT("ATTENTION: Seulement ");
    DEBUG_PRINT(initCount);
    DEBUG_PRINTLN(" corde(s) disponible(s)");
  }

  DEBUG_PRINTLN("=== Prêt à recevoir des commandes MIDI ===");
}

void loop() {
  // Lecture des commandes reçues via Serial
  while (Serial.available()) {
    char c = Serial.read();

    if (c == '\n' || c == '\r') {
      // Fin de ligne: traiter la commande
      if (cmdIndex > 0) {
        cmdBuffer[cmdIndex] = '\0';  // Terminer la chaîne
        processCommand(cmdBuffer);
        cmdIndex = 0;  // Reset du buffer
      }
    } else if (cmdIndex < CMD_BUFFER_SIZE - 1) {
      // Ajouter le caractère au buffer (avec protection overflow)
      cmdBuffer[cmdIndex++] = c;
    }
    // Si buffer plein, on ignore les caractères supplémentaires
  }

  instrument.update();
}

// Parse et exécute une commande
// Format: "P,<note>,<velocity>" pour play ou "S,<note>" pour stop
void processCommand(const char* cmd) {
  // Ignorer les commandes vides ou whitespace
  while (*cmd == ' ' || *cmd == '\t') cmd++;
  if (*cmd == '\0') return;

  if (cmd[0] == 'P' && cmd[1] == ',') {
    // Commande Play: P,note,velocity
    int note = 0;
    int velocity = 127;  // Valeur par défaut

    // Parser la note
    const char* ptr = cmd + 2;
    while (*ptr >= '0' && *ptr <= '9') {
      note = note * 10 + (*ptr - '0');
      ptr++;
    }

    // Parser la velocity si présente
    if (*ptr == ',') {
      ptr++;
      velocity = 0;
      while (*ptr >= '0' && *ptr <= '9') {
        velocity = velocity * 10 + (*ptr - '0');
        ptr++;
      }
    }

    // Validation
    if (note > 0 && note < 128 && velocity >= 0 && velocity <= 127) {
      instrument.play((byte)note, (byte)velocity);
    } else {
      DEBUG_PRINT("Commande invalide: ");
      DEBUG_PRINTLN(cmd);
    }

  } else if (cmd[0] == 'S' && cmd[1] == ',') {
    // Commande Stop: S,note
    int note = 0;

    // Parser la note
    const char* ptr = cmd + 2;
    while (*ptr >= '0' && *ptr <= '9') {
      note = note * 10 + (*ptr - '0');
      ptr++;
    }

    // Validation
    if (note > 0 && note < 128) {
      instrument.stop((byte)note);
    } else {
      DEBUG_PRINT("Commande invalide: ");
      DEBUG_PRINTLN(cmd);
    }

  } else if (cmd[0] == 'X') {
    // Commande spéciale: arrêter toutes les notes (panic)
    instrument.stopAll();

  } else if (cmd[0] == '?') {
    // Commande status
    DEBUG_PRINT("Notes en cours: ");
    DEBUG_PRINTLN(instrument.getPlayingCount());

  } else {
    DEBUG_PRINT("Commande inconnue: ");
    DEBUG_PRINTLN(cmd);
  }
}
