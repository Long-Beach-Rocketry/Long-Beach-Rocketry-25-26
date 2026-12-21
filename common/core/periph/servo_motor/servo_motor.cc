/**
 * @file servo_motor.cc
 * @brief Generic servo motor implementation
 */

#include "servo_motor.h"

namespace LBR
{

ServoMotor::ServoMotor(const ServoMotorParams& params)
    : pwm{params.pwm},
      min_pulse_width{params.min_pulse_width},
      max_pulse_width{params.max_pulse_width},
      max_angle{params.max_angle},
      frequency{params.frequency},
      period{frequency == 0 ? 0U : 1000000U / frequency},
      current_angle{0}
{
}

bool ServoMotor::init()
{
    initialized = false;
    if (frequency == 0 || period == 0)
    {
        return false;
    }

    if (min_pulse_width >= max_pulse_width)
    {
        return false;
    }

    if (max_angle == 0)
    {
        return false;
    }

    if (max_pulse_width > period)
    {
        return false;
    }

    if (!pwm.set_freq(frequency))
    {
        return false;
    }

    initialized = true;

    return set_angle(0);
}

bool ServoMotor::set_angle(float angle)
{
    if (!initialized)
    {
        return false;
    }
    if (angle > max_angle || angle < 0)
    {
        return false;
    }

    const float duty_cycle = calculate_duty_cycle(angle);

    if (!pwm.set_duty_cycle(duty_cycle))
    {
        return false;
    }

    current_angle = angle;
    return true;
}

float ServoMotor::calculate_duty_cycle(float angle) const
{
    // Linearly map the angle to a pulse width, then convert it to a
    // duty-cycle percentage: (pulse width / PWM period) * 100.
    const float pulse_range = static_cast<float>(max_pulse_width) -
                              static_cast<float>(min_pulse_width);

    const float pulse_width =
        static_cast<float>(min_pulse_width) + (pulse_range * angle) / max_angle;

    const float duty_cycle = (pulse_width * 100U + period / 2U) / period;

    return duty_cycle;
}
float ServoMotor::get_angle() const
{
    return current_angle;
}
}  // namespace LBR