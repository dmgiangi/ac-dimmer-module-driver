#include "DimmerCalculator.h"

#ifdef ARDUINO
#include <Arduino.h>
#else
// Mock implementation for native testing
#include <stdlib.h>
long map(long x, long in_min, long in_max, long out_min, long out_max) {
  return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}
#endif

uint16_t DimmerCalculator::calculateDelayTicks(uint8_t inputDuty, uint8_t minOutputPct, uint8_t maxOutputPct) {
    
    // 1. Remap Input Duty (0-100) to Output Brightness Range (min-max)
    // Example: 0->40, 100->90
    long targetBrightness = map(inputDuty, 0, 100, minOutputPct, maxOutputPct);

    // 2. Convert Brightness % to Firing Delay (Inverse relationship)
    // Brightness 0%   = MAX_DELAY (Long wait, late fire)
    // Brightness 100% = MIN_DELAY (Short wait, early fire)
    
    uint16_t targetDelayMicros;

    if (targetBrightness <= 0) {
        targetDelayMicros = AC_PERIOD_MICROS + 2000; // Fully OFF
    } else if (targetBrightness >= 100) {
        targetDelayMicros = MIN_DELAY_MICROS;        // Fully ON
    } else {
        // Map Brightness (0-100) to Delay (MAX-MIN)
        targetDelayMicros = map(targetBrightness, 0, 100, MAX_DELAY_MICROS, MIN_DELAY_MICROS);
    }

    // Convert microseconds to Timer1 ticks (0.5us per tick with Prescaler 8)
    return targetDelayMicros * 2;
}
