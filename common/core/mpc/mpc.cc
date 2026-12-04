#include "mpc.h"
#include <cmath>

namespace LBR
{
//Altitude and velocity come from the Kalman filter

MPC::MPC(const MPCParams& params_, const Atmosphere& atmosphere_)
    : params{params_}, atmosphere{atmosphere_}
{
}

// -----------------------------------------------------------------------------
// Predict apogee (AIAA 2024-83924, Eq. 7-9)
//   Fly a copy of the rocket forward with the flaps held at one angle, no
//   thrust, straight up, until it stops climbing. Each step:
//     rho     = atmosphere density at the current altitude
//     a_y     = -(1/2m) * rho * (n * Cd_flap * A_flap * sin(angle)
//                                + Cd_body * A_body) * v^2 - g
//     y_next  = y + v * dt + 1/2 * a_y * dt^2
//     v_next  = v + a_y * dt
//   Stop when v <= 0. The altitude there is the predicted apogee.
// -----------------------------------------------------------------------------
bool MPC::predict_apogee_m(double altitude_m, double velocity_mps,
                           double flap_angle_deg, double& apogee_out) const
{
    if (!std::isfinite(altitude_m) || !std::isfinite(velocity_mps) ||
        !std::isfinite(flap_angle_deg))
    {
        return false;
    }

    RocketDynamicModel rocket{params.rocket};
    if (!rocket.set_flap_angle_deg(flap_angle_deg))
    {
        return false;
    }

    RocketVariables state{};
    state.y_m = altitude_m;
    state.velocity_y_mps = velocity_mps;
    state.mass_kg = params.burnout_mass_kg;

    FlightInputs inputs{params.predict_dt_s, 0.0, 0.0, 0.0};

    for (int i = 0; i < params.max_predict_steps && state.velocity_y_mps > 0.0;
         ++i)
    {
        if (!atmosphere.density_kgm3(state.y_m, inputs.air_density_kgm3))
        {
            return false;
        }
        if (!rocket.step(state, inputs, state))
        {
            return false;
        }
    }

    apogee_out = state.y_m;
    return true;
}

// -----------------------------------------------------------------------------
// Best flap angle, bisection search
//   More flap always means more drag and a lower apogee, so:
//     1. Retracted still falls short   -> 0 deg, airbrakes can't add height
//     2. Fully deployed still too high -> 30 deg, use everything we have
//     3. Otherwise the answer is between, halve the range each iteration:
//          mid = (low + high) / 2
//          apogee(mid) > target -> need more drag, low = mid
//          apogee(mid) < target -> need less drag, high = mid
//   After n iterations the range is 30 / 2^n deg wide.
// -----------------------------------------------------------------------------
bool MPC::best_flap_angle_deg(double altitude_m, double velocity_mps,
                              double& angle_out) const
{
    double low = AirbrakeRetractedDeg;
    double high = AirbrakeDeployedDeg;
    const double target = params.target_apogee_m;
    double apogee = 0.0;

    // Undershooting
    if (!predict_apogee_m(altitude_m, velocity_mps, low, apogee))
    {
        return false;
    }
    if (apogee <= target)
    {
        angle_out = low;
        return true;
    }

    // overshooting
    if (!predict_apogee_m(altitude_m, velocity_mps, high, apogee))
    {
        return false;
    }
    if (apogee >= target)
    {
        angle_out = high;
        return true;
    }

    // bisectional search
    for (int i = 0; i < params.search_iterations; ++i)
    {
        const double mid = 0.5 * (low + high);
        if (!predict_apogee_m(altitude_m, velocity_mps, mid, apogee))
        {
            return false;
        }
        if (apogee > target)
        {
            low = mid;
        }
        else
        {
            high = mid;
        }
    }

    const double angle = 0.5 * (low + high);      // bisection's answer, e.g. 13.6
    const double step = params.flap_step_deg;     // e.g. 3
    if (step <= 0.0)
    {
        angle_out = angle;                        // step 0 = old behavior, any angle
        return true;
    }

    // The step below and above the answer
    const double below = std::floor(angle / step) * step;            // 12
    const double above = std::fmin(below + step, AirbrakeDeployedDeg); // 15, never past 30

    // Predict the apogee at both
    double apogee_below = 0.0;
    double apogee_above = 0.0;
    if (!predict_apogee_m(altitude_m, velocity_mps, below, apogee_below) ||
        !predict_apogee_m(altitude_m, velocity_mps, above, apogee_above))
    {
        return false;                             // a prediction failed, retract
    }

    // Keep whichever lands closer to the target
    angle_out = std::fabs(apogee_below - target) <= std::fabs(apogee_above - target)
                   ? below
                    : above;
    return true;
    }

}  // namespace LBR