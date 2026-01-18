#include <Arduino.h>
#include "DimmerCalculator.h"

// --- Configuration ---
// Uncomment the line below to enable Calibration Mode (Generates PWM on D6)
// #define CALIBRATION_MODE

// Output Scaling Limits (0-100%)
const uint8_t OUTPUT_MIN_PERCENT = 35;
const uint8_t OUTPUT_MAX_PERCENT = 100;

// --- Hardware & Pin Definitions ---
namespace Pin {
    const uint8_t ZC = 2;        // Zero-Cross Detection (INT0)
    const uint8_t TRIAC = 4;     // Triac Trigger Output
    const uint8_t PWM_OUT = 6;   // PWM Generator Output (Calibration)
    const uint8_t PWM_IN = 8;    // PWM Signal Input (PCINT0)
}

// --- Constants ---
const uint16_t TRIAC_PULSE_MICROS = 10;
const unsigned long CALIBRATION_UPDATE_MS = 1500;
const unsigned long LOG_INTERVAL_MS = 500;

// --- Global Volatile State (ISR Shared) ---
struct VolatileState {
    volatile unsigned long pwmRiseTime = 0;
    volatile unsigned long pwmHighTime = 0;
    volatile unsigned long pwmPeriod = 0;
    volatile bool pwmUpdated = false;
    volatile uint16_t fireDelayTicks = 0;
    volatile unsigned long zcCounter = 0;
};

VolatileState volatileState;

// --- Service Function Prototypes ---
void setupHardware();
void runCalibrationService(uint8_t &targetDutyRef);
uint8_t getPwmDutyCycle();
void updateDimmerState(uint8_t dutyCycle);
void logSystemStatus(uint8_t currentDuty, uint8_t targetDuty, uint16_t delayTicks);

// --- ISR Prototypes ---
void onZeroCross();

// ================================================================
// Main Lifecycle
// ================================================================

void setup() {
    Serial.begin(115200);
    setupHardware();
    Serial.println("AC Dimmer Initialized.");
    
    #ifdef CALIBRATION_MODE
    Serial.println("WARNING: CALIBRATION_MODE Enabled.");
    Serial.println("--> PWM Signal Generated on Pin D6. Connect D6 to D8. <--");
    #endif
}

void loop() {
    // 1. Calibration Service (Optional)
    uint8_t calibrationTarget = 0; 
    #ifdef CALIBRATION_MODE
    runCalibrationService(calibrationTarget);
    #endif

    // 2. Input Processing Service
    uint8_t currentDuty = getPwmDutyCycle();

    // 3. Core Logic Service
    updateDimmerState(currentDuty);

    // 4. Logging Service
    // Map the input duty to the output range for display
    uint8_t mappedDuty = map(currentDuty, 0, 100, OUTPUT_MIN_PERCENT, OUTPUT_MAX_PERCENT);

    uint16_t currentTicks;
    noInterrupts();
    currentTicks = volatileState.fireDelayTicks;
    interrupts();
    
    logSystemStatus(mappedDuty, calibrationTarget, currentTicks);
}

// ================================================================
// Service Implementations
// ================================================================

void setupHardware() {
    // Pin Configuration
    pinMode(Pin::TRIAC, OUTPUT);
    digitalWrite(Pin::TRIAC, LOW);
    
    // Inputs with Pull-up for stability
    pinMode(Pin::ZC, INPUT_PULLUP);
    pinMode(Pin::PWM_IN, INPUT_PULLUP);

    #ifdef CALIBRATION_MODE
    pinMode(Pin::PWM_OUT, OUTPUT);
    #endif

    // Interrupt Configuration
    noInterrupts();
    
    // 1. PCINT for PWM Input (Port B)
    PCICR |= (1 << PCIE0);    
    PCMSK0 |= (1 << PCINT0);  

    // 2. Timer1 for Phase Control
    TCCR1A = 0; 
    TCCR1B = 0;
    TCCR1B |= (1 << CS11); // Prescaler 8 (0.5us per tick)
    TIMSK1 = 0;

    // 3. Zero-Cross Interrupt
    attachInterrupt(digitalPinToInterrupt(Pin::ZC), onZeroCross, CHANGE);
    
    interrupts();
}

void runCalibrationService(uint8_t &targetDutyRef) {
    static unsigned long lastUpdate = 0;
    static int8_t direction = 1; 
    static uint8_t simDuty = 0;

    targetDutyRef = simDuty;

    if (millis() - lastUpdate > CALIBRATION_UPDATE_MS) {
        lastUpdate = millis();
        
        if (direction > 0) {
            if (simDuty + 5 <= 100) simDuty += 5;
            else { simDuty = 100; direction = -1; }
        } else {
            if (simDuty >= 5) simDuty -= 5;
            else { simDuty = 0; direction = 1; }
        }

        analogWrite(Pin::PWM_OUT, map(simDuty, 0, 100, 0, 255));
    }
}

uint8_t getPwmDutyCycle() {
    static uint8_t cachedDuty = 0;
    unsigned long highT = 0;
    unsigned long periodT = 0;
    bool hasUpdate = false;

    noInterrupts();
    if (volatileState.pwmUpdated) {
        highT = volatileState.pwmHighTime;
        periodT = volatileState.pwmPeriod;
        volatileState.pwmUpdated = false;
        hasUpdate = true;
    }
    interrupts();

    if (hasUpdate && periodT > 0) {
        unsigned long duty = (highT * 100) / periodT;
        if (duty > 100) duty = 100;
        cachedDuty = (uint8_t)duty;
    }

    return cachedDuty;
}

void updateDimmerState(uint8_t dutyCycle) {
    // Uses the new constants for scaling
    uint16_t ticks = DimmerCalculator::calculateDelayTicks(dutyCycle, OUTPUT_MIN_PERCENT, OUTPUT_MAX_PERCENT);
    
    noInterrupts();
    volatileState.fireDelayTicks = ticks;
    interrupts();
}

void logSystemStatus(uint8_t currentDuty, uint8_t targetDuty, uint16_t delayTicks) {
    static unsigned long lastLog = 0;
    
    if (millis() - lastLog > LOG_INTERVAL_MS) {
        lastLog = millis();
        
        Serial.print("Duty: ");
        Serial.print(currentDuty);
        
        #ifdef CALIBRATION_MODE
        Serial.print("% (Target: ");
        Serial.print(targetDuty);
        Serial.print("%)");
        #else
        Serial.print("%");
        #endif

        Serial.print(" | Ticks: ");
        Serial.print(delayTicks);
        Serial.print(" | ZC Count: ");
        Serial.println(volatileState.zcCounter);
    }
}

// ================================================================
// Interrupt Service Routines (ISRs)
// ================================================================

void onZeroCross() {
    volatileState.zcCounter++;

    if (volatileState.fireDelayTicks > (AC_PERIOD_MICROS * 2)) {
        return; 
    }

    if (volatileState.fireDelayTicks < 200) { 
        digitalWrite(Pin::TRIAC, HIGH);
        delayMicroseconds(TRIAC_PULSE_MICROS); 
        digitalWrite(Pin::TRIAC, LOW);
        return;
    }

    TCNT1 = 0; 
    OCR1A = volatileState.fireDelayTicks; 
    TIFR1 |= (1 << OCF1A);  
    TIMSK1 |= (1 << OCIE1A); 
}

ISR(TIMER1_COMPA_vect) {
    digitalWrite(Pin::TRIAC, HIGH);
    delayMicroseconds(TRIAC_PULSE_MICROS); 
    digitalWrite(Pin::TRIAC, LOW);
    TIMSK1 &= ~(1 << OCIE1A);
}

ISR(PCINT0_vect) {
    bool pinState = (PINB & (1 << PB0)); 
    unsigned long now = micros();
    static unsigned long lastRiseTime = 0;

    if (pinState) { 
        if (lastRiseTime != 0) {
            volatileState.pwmPeriod = now - lastRiseTime;
        }
        lastRiseTime = now;
        volatileState.pwmRiseTime = now;
    } else { 
        if (volatileState.pwmRiseTime != 0) {
            volatileState.pwmHighTime = now - volatileState.pwmRiseTime;
            volatileState.pwmUpdated = true;
        }
    }
}