/**
 * @file servo_motor_inverse.h
 * @brief Converts a servo PWM duty cycle back into an estimated angle
 */

#pragma once

#include <cstdint>

namespace LBR
{

struct ServoMotorInverseParams
{
    uint16_t min_pulse_width;
    uint16_t max_pulse_width;
    uint16_t max_angle;
    uint32_t frequency;
};

class ServoMotorInverse
{
public:
    /**
     * @brief Creates an inverse servo motor driver
     *
     * @param params Servo pulse width, angle, and frequency configuration
     */
    explicit ServoMotorInverse(const ServoMotorInverseParams& params);

    /**
     * @brief Converts a PWM duty cycle into an estimated servo angle
     *
     * @param duty_cycle PWM duty cycle as a percentage from 0 to 100
     * @param angle Output parameter for the estimated angle
     * @return true if the duty cycle maps to a valid angle, false otherwise
     */
    bool get_angle(uint8_t duty_cycle, uint16_t& angle) const;

private:
    uint16_t min_pulse_width;
    uint16_t max_pulse_width;
    uint16_t max_angle;
    uint32_t frequency;
    uint32_t period;
};

}  // namespace LBR