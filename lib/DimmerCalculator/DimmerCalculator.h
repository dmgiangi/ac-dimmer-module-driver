#ifndef DIMMER_CALCULATOR_H
#define DIMMER_CALCULATOR_H

#include <stdint.h>

// Constants shared between logic and main code
#define AC_PERIOD_MICROS 10000    // 50Hz half-cycle
#define MIN_DELAY_MICROS 1000     // Safety buffer (Max Brightness)
#define MAX_DELAY_MICROS 9000     // Safety buffer (Min Brightness)

class DimmerCalculator {
public:
    /**
     * Calculates the Timer1 ticks required for the TRIAC firing delay.
     * Applies remapping from input duty cycle to output range.
     * 
     * @param inputDuty Input Duty Cycle (0-100)
     * @param minOutputPct Minimum Output Brightness % (e.g., 40 for Fan min speed)
     * @param maxOutputPct Maximum Output Brightness % (e.g., 90 for safety)
     * @return uint16_t Timer1 ticks (0.5us per tick)
     */
    static uint16_t calculateDelayTicks(uint8_t inputDuty, uint8_t minOutputPct, uint8_t maxOutputPct);
};

#endif