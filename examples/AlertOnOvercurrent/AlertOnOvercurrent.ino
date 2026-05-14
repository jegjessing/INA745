// AlertOnOvercurrent.ino - drive the INA745 ALERT pin when the current
// exceeds a user-defined threshold, and clear the latched alert by
// reading DIAG_ALRT after the condition has gone away.
//
// Wire ALERT (open-drain) to an Arduino input pin with a pull-up to VS;
// edit ALERT_PIN to match your wiring.

#include <Wire.h>
#include <INA745.h>

const uint8_t ALERT_PIN     = 2;
const float   OC_THRESHOLD  = 2.5f;  // amperes

INA745 ina;
volatile bool alertFired = false;

void onAlert() { alertFired = true; }

void setup() {
    Serial.begin(115200);
    while (!Serial && millis() < 3000) {}

    Wire.begin();

    if (!ina.begin()) {
        Serial.println(F("INA745 not found."));
        while (true) { delay(1000); }
    }

    // Latched, active-low (default polarity).
    ina.setAlertLatched(true);
    ina.setAlertPolarityInverted(false);

    // Trigger ALERT on averaged value rather than every ADC sample.
    ina.setAlertOnAveraged(true);
    ina.setAveraging(INA745_AVG_64);

    ina.setCurrentOverLimit(OC_THRESHOLD);

    pinMode(ALERT_PIN, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(ALERT_PIN), onAlert, FALLING);

    Serial.print(F("Watching for I > "));
    Serial.print(OC_THRESHOLD, 2);
    Serial.println(F(" A"));
}

void loop() {
    if (alertFired) {
        alertFired = false;
        uint16_t diag = ina.readDiagAlert(); // reading also clears latched flags
        Serial.print(F("ALERT! DIAG_ALRT = 0x"));
        Serial.print(diag, HEX);
        Serial.print(F("  I = "));
        Serial.print(ina.current() * 1000.0f, 1);
        Serial.println(F(" mA"));
    }

    delay(100);
}
