#include <MIDIUSB.h>

// Constantes MIDI
const byte MIDI_NOTE_ON = 0x90;   // Note On (canal 0)
const byte MIDI_NOTE_OFF = 0x80; // Note Off (canal 0)
const byte MIDI_CHANNEL_MASK = 0x0F;
const byte MIDI_STATUS_MASK = 0xF0;

void setup() {
  Serial.begin(9600);       // Communication série pour le débogage
  Serial1.begin(115200);    // Communication avec l'Arduino Uno (même baud rate)
}

void loop() {
  // Lire les messages MIDI reçus via USB
  midiEventPacket_t rxEvent = MidiUSB.read();

  // Vérifier si un événement MIDI valide a été reçu
  if (rxEvent.header != 0) {
    byte status = rxEvent.byte1 & MIDI_STATUS_MASK;
    byte note = rxEvent.byte2;
    byte velocity = rxEvent.byte3;

    // Traiter Note On et Note Off
    if (status == MIDI_NOTE_ON && velocity > 0) {
      // Note On avec velocity > 0 → jouer la note
      Serial1.print("P,");
      Serial1.print(note);
      Serial1.print(",");
      Serial1.println(velocity);
    }
    else if (status == MIDI_NOTE_OFF || (status == MIDI_NOTE_ON && velocity == 0)) {
      // Note Off OU Note On avec velocity 0 → arrêter la note
      Serial1.print("S,");
      Serial1.println(note);
    }

    // Debug sur Serial
    Serial.print("MIDI: status=0x");
    Serial.print(status, HEX);
    Serial.print(" note=");
    Serial.print(note);
    Serial.print(" vel=");
    Serial.println(velocity);
  }
}
