#ifndef PIN_DEFINITIONS_H
#define PIN_DEFINITIONS_H

// IR obstacle sensors (active LOW: output goes LOW when the beam is broken)
#define IR_1 2      // outer sensor  (crossed first on entry)
#define IR_2 3      // inner sensor  (crossed first on exit)

#define LIGHT 13     // load / lamp, driven HIGH when more than one person is in

// I2C LCD (fixed on the ATmega328: SDA = A4, SCL = A5)
#define I2C_SDA A4
#define I2C_SCL A5

#endif // PIN_DEFINITIONS_H
