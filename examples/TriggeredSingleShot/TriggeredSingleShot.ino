// TriggeredSingleShot.ino - take one measurement on demand instead of
// running the ADC continuously. Useful for battery-powered designs where
// you want the device idle between samples.
//
// In triggered mode the device performs one conversion of the selected
// inputs and then returns to shutdown (~5 µA). The ENERGY and CHARGE
// accumulators do NOT update in triggered mode - only the instantaneous
// VBUS / CURRENT / DIETEMP / POWER registers.
//
// Wiring is the same as BasicMeasurement.

#include <Wire.h>
#include <INA745.h>

INA745 ina;

const unsigned long SAMPLE_PERIOD_MS = 5000;   // one sample every 5 s
const unsigned long CONV_TIMEOUT_MS  = 50;     // generous upper bound

static bool triggerOneShot() {
    // Writing MODE re-arms the trigger; per the datasheet, writing to
    // ADC_CONFIG starts a fresh conversion cycle. Selecting "triggered
    // temperature, current, and bus voltage" gives us everything except
    // the accumulators.
    if (!ina.setMode(INA745_MODE_TRIG_TEMP_CURRENT_BUS)) return false;

    // Wait for CNVRF in DIAG_ALRT to indicate the conversion is done.
    // With the reset-default conv times (1052 µs each) plus AVG=1, a
    // full bus+shunt+temp cycle is around 3-4 ms - the 50 ms timeout is
    // far more than enough headroom for any AVG/CT combination this
    // example uses.
    unsigned long start = millis();
    while (millis() - start < CONV_TIMEOUT_MS) {
        if (ina.conversionReady()) return true;
        delay(1);
    }
    return false;
}

void setup() {
    Serial.begin(115200);
    while (!Serial && millis() < 3000) {}

    Wire.begin();

    if (!ina.begin()) {
        Serial.println(F("INA745 not found."));
        while (true) { delay(1000); }
    }

    // Put the part to sleep until we explicitly ask for a sample.
    ina.setMode(INA745_MODE_SHUTDOWN);

    // Keep the conversion-time defaults (1052 µs each) and AVG = 1 for
    // the fastest single-shot turnaround. Bump averaging up here if you
    // want lower noise at the cost of a longer conversion window.
    ina.setAveraging(INA745_AVG_1);
}

void loop() {
    if (triggerOneShot()) {
        Serial.print(F("Vbus = "));
        Serial.print(ina.busVoltage(), 3);
        Serial.print(F(" V, I = "));
        Serial.print(ina.current() * 1000.0f, 2);
        Serial.print(F(" mA, P = "));
        Serial.print(ina.power(), 3);
        Serial.print(F(" W, Tdie = "));
        Serial.print(ina.dieTemperature(), 1);
        Serial.println(F(" C"));
    } else {
        Serial.println(F("Conversion did not complete in time."));
    }

    delay(SAMPLE_PERIOD_MS);
}
