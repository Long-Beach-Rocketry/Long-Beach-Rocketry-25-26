#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include "atmosphere.h"
#include "mpc.h"
#include "rocket_dynamics.h"

using namespace LBR;

namespace
{

// -----------------------------------------------------------------------------
// Launch settings, placeholders until the real numbers come in
// -----------------------------------------------------------------------------
static constexpr double LaunchElevationM{366.0};  // Launch pad above sea level
static constexpr double TargetApogeeFt{4000.0};  // Default, or pass one in feet
static constexpr double TrueDragScale{
    1.0};  // Real drag / MPC's drag, or pass one

static constexpr double MassKg{20.0};    // Mass during the flight, fuel ignored
static constexpr double ThrustN{675.0};  // Average motor thrust
static constexpr double BurnTimeS{6.0};  // Motor burn time
static constexpr double LaunchTiltDeg{
    0.0};  // Tilt from vertical, 0 = straight up

static constexpr double SimDtS{0.01};        // Real flight steps at 100 Hz
static constexpr int StepsPerMpcUpdate{10};  // MPC runs at 10 Hz
static constexpr double FlapRateDegPerS{
    60.0};                                 // How fast the servo moves flaps
static constexpr double PrintEveryS{1.0};  // Table row interval
static constexpr double MetersToFeet{3.28084};

// What the MPC believes about the rocket. drag_scale makes the simulated
// "real" rocket draggier (1.10 = 10% more drag) to test a wrong model.
RocketProperties rocket_properties(double drag_scale = 1.0)
{
    return RocketProperties{
        .rocket_coefficient_of_drag = 0.5 * drag_scale,
        .rocket_reference_area_m2 = 0.01,
        .flaps = {.count = 4,
                  .reference_area_m2 = 0.002,
                  .coefficient_of_drag = 1.2 * drag_scale,
                  .angle_deg = AirbrakeRetractedDeg},
    };
}

// Moves the flap toward the MPC's angle, no faster than the servo can
double move_flap(double current_deg, double commanded_deg)
{
    const double max_change = FlapRateDegPerS * SimDtS;
    return current_deg +
           std::clamp(commanded_deg - current_deg, -max_change, max_change);
}

// One CSV row per flight step, for plot_mpc_sim.py. The predicted apogee is
// nan until the MPC first runs.
void write_csv_row(std::FILE* csv, const char* run,
                   const RocketVariables& state, double flap_deg,
                   double predicted_m, double target_m)
{
    if (predicted_m > 0.0)
    {
        std::fprintf(csv, "%s,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n", run,
                     state.time_s, state.y_m, state.velocity_y_mps, flap_deg,
                     predicted_m, target_m);
    }
    else
    {
        std::fprintf(csv, "%s,%.3f,%.3f,%.3f,%.3f,nan,%.3f\n", run,
                     state.time_s, state.y_m, state.velocity_y_mps, flap_deg,
                     target_m);
    }
}

// -----------------------------------------------------------------------------
// One launch: the rocket dynamics model plays the real rocket at 100 Hz, and
// this loop plays the airbrake state machine, calling the MPC during coast
// -----------------------------------------------------------------------------
bool fly(const Atmosphere& atmosphere, const MPC& mpc, double target_m,
         double drag_scale, bool airbrakes_enabled, std::FILE* csv,
         double& apogee_out)
{
    const char* run = airbrakes_enabled ? "airbrake" : "baseline";
    RocketDynamicModel rocket{rocket_properties(drag_scale)};
    RocketVariables state{};
    state.mass_kg = MassKg;

    double flap_deg = AirbrakeRetractedDeg;
    double commanded_deg = AirbrakeRetractedDeg;
    double predicted_m = 0.0;
    double next_print_s = 0.0;

    std::printf("\n%s\n", airbrakes_enabled ? "=== With airbrakes (MPC)"
                                            : "=== Baseline, no airbrakes");
    std::printf("%7s %10s %10s %9s %13s\n", "time_s", "alt_m", "vel_mps",
                "flap_deg", "predicted_m");

    for (int step = 0;; ++step)
    {
        const bool motor_burning = state.time_s < BurnTimeS;
        const bool coasting = !motor_burning && state.velocity_y_mps > 0.0;

        // Apogee: the rocket stopped climbing after burnout
        if (!motor_burning && !coasting)
        {
            std::printf("%7.2f %10.1f %10.1f %9.2f %13s  <- apogee\n",
                        state.time_s, state.y_m, state.velocity_y_mps, flap_deg,
                        "");
            write_csv_row(csv, run, state, flap_deg, predicted_m, target_m);
            apogee_out = state.y_m;
            return true;
        }

        // Airbrake state machine: ask the MPC for an angle at 10 Hz in coast
        if (airbrakes_enabled && coasting && step % StepsPerMpcUpdate == 0)
        {
            if (!mpc.best_flap_angle_deg(state.y_m, state.velocity_y_mps,
                                         commanded_deg) ||
                !mpc.predict_apogee_m(state.y_m, state.velocity_y_mps,
                                      commanded_deg, predicted_m))
            {
                commanded_deg = AirbrakeRetractedDeg;  // Failed, retract
            }
        }
        flap_deg = move_flap(flap_deg, commanded_deg);
        rocket.set_flap_angle_deg(flap_deg);
        write_csv_row(csv, run, state, flap_deg, predicted_m, target_m);

        if (state.time_s >= next_print_s)
        {
            std::printf("%7.2f %10.1f %10.1f %9.2f ", state.time_s, state.y_m,
                        state.velocity_y_mps, flap_deg);
            if (predicted_m > 0.0)
            {
                std::printf("%13.1f\n", predicted_m);
            }
            else
            {
                std::printf("%13s\n", "-");  // MPC hasn't run yet
            }
            next_print_s += PrintEveryS;
        }

        // One real flight step
        FlightInputs inputs{.dt_s = SimDtS,
                            .thrust_n = motor_burning ? ThrustN : 0.0,
                            .body_angle_deg = LaunchTiltDeg,
                            .air_density_kgm3 = 0.0};
        if (!atmosphere.density_kgm3(state.y_m, inputs.air_density_kgm3) ||
            !rocket.step(state, inputs, state))
        {
            std::printf("Simulation failed at t = %.2f s\n", state.time_s);
            return false;
        }
    }
}

}  // namespace

int main(int argc, char** argv)
{
    // Optional: target apogee in feet, real drag scale, CSV file to write
    //   ./mpc_sim 3800 1.1 flight.csv
    const double target_ft = argc > 1 ? std::atof(argv[1]) : TargetApogeeFt;
    const double drag_scale = argc > 2 ? std::atof(argv[2]) : TrueDragScale;
    const char* csv_path = argc > 3 ? argv[3] : "mpc_sim_flight.csv";
    const double target_m = target_ft / MetersToFeet;

    AtmosphereConditions launch_conditions{};
    if (!Atmosphere::standard_atmosphere(LaunchElevationM, launch_conditions))
    {
        std::printf("Bad launch elevation\n");
        return 1;
    }
    const Atmosphere atmosphere{launch_conditions};

    const MPCParams params{.rocket = rocket_properties(),
                           .burnout_mass_kg = MassKg,
                           .target_apogee_m = target_m};
    const MPC mpc{params, atmosphere};

    // Flight data for plot_mpc_sim.py, one row per 0.01 s step
    std::FILE* csv = std::fopen(csv_path, "w");
    if (csv == nullptr)
    {
        std::printf("Could not open %s\n", csv_path);
        return 1;
    }
    std::fprintf(csv,
                 "run,time_s,altitude_m,velocity_mps,flap_deg,"
                 "predicted_apogee_m,target_apogee_m\n");

    double baseline_m = 0.0;
    double airbrake_m = 0.0;
    const bool flew =
        fly(atmosphere, mpc, target_m, drag_scale, false, csv, baseline_m) &&
        fly(atmosphere, mpc, target_m, drag_scale, true, csv, airbrake_m);
    std::fclose(csv);
    if (!flew)
    {
        return 1;
    }

    std::printf("\n%-24s %8.2f x the MPC's model\n", "Real drag:", drag_scale);
    std::printf("%-24s %8.1f m  %8.0f ft\n", "Target apogee:", target_m,
                target_ft);
    std::printf("%-24s %8.1f m  %8.0f ft\n", "Baseline apogee:", baseline_m,
                baseline_m * MetersToFeet);
    std::printf("%-24s %8.1f m  %8.0f ft\n", "Airbrake apogee:", airbrake_m,
                airbrake_m * MetersToFeet);
    std::printf("%-24s %+8.1f m  %+8.0f ft\n",
                "Airbrake miss:", airbrake_m - target_m,
                (airbrake_m - target_m) * MetersToFeet);
    std::printf("\nFlight data saved to %s\n", csv_path);
    std::printf("Plot it: python3 plot_mpc_sim.py %s\n", csv_path);
    return 0;
}