#include <unity.h>
#include "DimmerCalculator.h"

void setUp(void) {
    // set stuff up here
}

void tearDown(void) {
    // clean stuff up here
}

void test_zero_duty_default_limits(void) {
    uint16_t ticks = DimmerCalculator::calculateDelayTicks(0, 0, 100);
    TEST_ASSERT_EQUAL_UINT16((AC_PERIOD_MICROS + 2000) * 2, ticks);
}

void test_full_duty_default_limits(void) {
    uint16_t ticks = DimmerCalculator::calculateDelayTicks(100, 0, 100);
    TEST_ASSERT_EQUAL_UINT16(MIN_DELAY_MICROS * 2, ticks);
}

void test_scaling_limits_min(void) {
    // Input 0 -> Output 40%
    uint16_t ticks = DimmerCalculator::calculateDelayTicks(0, 40, 90);
    // Calc: 40% Brightness. Map(40, 0, 100, 9000, 1000) = 5800us. Ticks = 11600.
    TEST_ASSERT_EQUAL_UINT16(11600, ticks);
}

void test_scaling_limits_max(void) {
    // Input 100 -> Output 90%
    uint16_t ticks = DimmerCalculator::calculateDelayTicks(100, 40, 90);
    // Calc: 90% Brightness. Map(90, 0, 100, 9000, 1000) = 1800us. Ticks = 3600.
    TEST_ASSERT_EQUAL_UINT16(3600, ticks);
}

void test_scaling_mid_range(void) {
    // NEW TEST: Mid-range Linearity
    // Input 50% (Mid) with Range 40-90%
    // Expected Output Brightness = 65% (Midway between 40 and 90)
    
    // Calc Delay for 65%:
    // map(65, 0, 100, 9000, 1000)
    // = 9000 + 65 * (1000 - 9000) / 100
    // = 9000 + 65 * (-80)
    // = 9000 - 5200 = 3800 micros
    
    uint16_t ticks = DimmerCalculator::calculateDelayTicks(50, 40, 90);
    
    // Expected Ticks = 3800 * 2 = 7600
    TEST_ASSERT_EQUAL_UINT16(7600, ticks);
}

void test_input_overflow_safety(void) {
    // NEW TEST: Input > 100 should be clamped or handled safely logic dependent.
    // In our implementation, 'map' will extrapolate! 
    // map(110, 0, 100, 0, 100) -> 110.
    // However, the subsequent logic: if (targetBrightness >= 100) -> MIN_DELAY
    // So it should safely saturate to Max Brightness.
    
    uint16_t ticks = DimmerCalculator::calculateDelayTicks(110, 0, 100);
    TEST_ASSERT_EQUAL_UINT16(MIN_DELAY_MICROS * 2, ticks);
}

int main(int argc, char **argv) {
    UNITY_BEGIN();
    RUN_TEST(test_zero_duty_default_limits);
    RUN_TEST(test_full_duty_default_limits);
    RUN_TEST(test_scaling_limits_min);
    RUN_TEST(test_scaling_limits_max);
    RUN_TEST(test_scaling_mid_range);
    RUN_TEST(test_input_overflow_safety);
    UNITY_END();

    return 0;
}