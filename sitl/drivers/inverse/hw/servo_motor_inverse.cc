/**
 * @file servo_motor_inverse.cpp
 * @brief Converts a servo PWM duty cycle back into an estimated angle
 */

#include "servo_motor_inverse.h"

namespace LBR
{

ServoMotorInverse::ServoMotorInverse(const ServoMotorInverseParams& params)
    : min_pulse_width{params.min_pulse_width},
      max_pulse_width{params.max_pulse_width},
      max_angle{params.max_angle},
      frequency{params.frequency},
      period{frequency == 0 ? 0U : 1000000U / frequency}
{
}

bool ServoMotorInverse::get_angle(uint8_t duty_cycle, uint16_t& angle) const
{
    if (frequency == 0 || period == 0 ||
        min_pulse_width >= max_pulse_width ||
        max_angle == 0 ||
        max_pulse_width > period ||
        duty_cycle > 100)
    {
        return false;
    }

    // Find the whole-number duty cycles produced for the endpoint pulse widths.
    const uint32_t min_duty_cycle =
        (static_cast<uint32_t>(min_pulse_width) * 100U + period / 2U) / period;
    const uint32_t max_duty_cycle =
        (static_cast<uint32_t>(max_pulse_width) * 100U + period / 2U) / period;

    // Reject duty cycles outside the configured servo range.
    if (duty_cycle < min_duty_cycle ||
        duty_cycle > max_duty_cycle ||
        min_duty_cycle >= max_duty_cycle)
    {
        return false;
    }

    // Map the duty-cycle range back to the angle range.
    const uint32_t duty_range = max_duty_cycle - min_duty_cycle;
    const uint32_t duty_offset = duty_cycle - min_duty_cycle;

    // Round to the nearest whole degree.
    const uint32_t estimated_angle =
        (duty_offset * max_angle + duty_range / 2U) / duty_range;

    angle = static_cast<uint16_t>(estimated_angle);
    return true;
}

}  // namespace LBR