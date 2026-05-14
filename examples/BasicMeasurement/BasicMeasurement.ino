// BasicMeasurement.ino - read voltage / current / power / temperature from
// an INA745A-Q1 over I2C and print to the serial monitor.
//
// Wiring:
//   VS   -> 3.3 V or 5 V
//   GND  -> GND
//   SDA  -> Arduino SDA
//   SCL  -> Arduino SCL
//   A1   -> GND      (sets I2C address to 0x40)
//   A0   -> GND
//   IS+  -> high side of the load
//   IS-  -> load
//   VBUS -> bus rail being monitored

#include <Wire.h>
#include <INA745.h>

INA745 ina;

void setup() {
    Serial.begin(115200);
    while (!Serial && millis() < 3000) { /* wait for USB CDC */ }

    Wire.begin();

    if (!ina.begin(INA745_ADDR_DEFAULT, &Wire)) {
        Serial.println(F("INA745 not found - check wiring / address pins."));
        while (true) { delay(1000); }
    }

    Serial.print(F("INA745 manufacturer ID: 0x"));
    Serial.println(ina.manufacturerID(), HEX);

    // Default mode is already continuous-everything (ADC_CONFIG reset = 0xFB68).
    // Increase averaging a little for steadier readings:
    ina.setAveraging(INA745_AVG_64);
}

void loop() {
    Serial.print(F("Vbus = "));
    Serial.print(ina.busVoltage(), 3);
    Serial.print(F(" V, I = "));
    Serial.print(ina.current() * 1000.0f, 2);
    Serial.print(F(" mA, P = "));
    Serial.print(ina.power(), 3);
    Serial.print(F(" W, Tdie = "));
    Serial.print(ina.dieTemperature(), 1);
    Serial.println(F(" C"));

    delay(500);
}
