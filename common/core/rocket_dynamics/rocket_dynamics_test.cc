#include "rocket_dynamics.h"
#include <gtest/gtest.h>
#include <cmath>
#include <cstdio>

using namespace LBR;

namespace
{

static constexpr double GravityMps2{9.80665};
static constexpr double SquareInchesToM2{0.00064516};
static constexpr double FeetToMeters{0.3048};
static constexpr double AirDensityKgm3{1.121};
static constexpr double MassKg{20.0};

// Rocket geometry from the flap area table: 4 in body tube, 4 flaps of
// 4 in^2 each. Cd = 1 everywhere so drag area = physical area.
RocketProperties unit_cd_rocket()
{
    return RocketProperties{
        .rocket_coefficient_of_drag = 1.0,
        .rocket_reference_area_m2 = 12.566 * SquareInchesToM2,
        .flaps = {.count = 4,
                  .reference_area_m2 = 4.0 * SquareInchesToM2,
                  .coefficient_of_drag = 1.0,
                  .angle_deg = AirbrakeRetractedDeg},
    };
}

// Same rocket with drag coefficients fit to the CFD table:
// body Cd from the 0 deg row, flap Cd from the 30 deg row
RocketProperties cfd_rocket()
{
    RocketProperties rocket = unit_cd_rocket();
    rocket.rocket_coefficient_of_drag = 0.433;
    rocket.flaps.coefficient_of_drag = 0.320;
    return rocket;
}

// Drag force (N) on the rocket from one step at a speed
double drag_force_n(const RocketProperties& properties, double angle_deg,
                    double speed_mps)
{
    RocketDynamicModel rocket{properties};
    EXPECT_TRUE(rocket.set_flap_angle_deg(angle_deg));

    RocketVariables state{};
    state.velocity_y_mps = speed_mps;
    state.mass_kg = MassKg;
    const FlightInputs coast{.dt_s = 0.001,
                             .thrust_n = 0.0,
                             .body_angle_deg = 0.0,
                             .air_density_kgm3 = AirDensityKgm3};
    EXPECT_TRUE(rocket.step(state, coast, state));

    // Drag force from the acceleration, F = m * (a + g)
    return -(state.acceleration_y_mps2 + GravityMps2) * MassKg;
}

// Flap area table: extension angle (deg) -> total rocket area, 4 flaps (in^2)
struct FlapAreaRow
{
    double angle_deg;
    double total_area_in2;
};

static constexpr FlapAreaRow FlapAreaTable[] = {
    {0.0, 12.566},  {5.0, 13.961},  {10.0, 15.345}, {15.0, 16.707},
    {20.0, 18.039}, {25.0, 19.328}, {30.0, 20.566},
};

// CFD table: rocket Cd (referenced to the 12.57 in^2 body) at a flap angle
// and speed. 5 and 15 deg are left out, the CFD gives them less drag than
// 0 and 10 deg, which can't be right.
struct CfdRow
{
    double angle_deg;
    double speed_ftps;
    double cd;
};

static constexpr CfdRow CfdTable[] = {
    {0.0, 100.0, 0.4439},  {0.0, 200.0, 0.4299},  {0.0, 275.0, 0.4245},
    {10.0, 100.0, 0.4829}, {10.0, 200.0, 0.4668}, {10.0, 275.0, 0.4622},
    {20.0, 100.0, 0.5655}, {20.0, 200.0, 0.5470}, {20.0, 275.0, 0.5404},
    {30.0, 100.0, 0.6516}, {30.0, 200.0, 0.6328}, {30.0, 275.0, 0.6255},
};

}  // namespace

// Every row of the flap area table: the model's drag, F = 1/2 rho v^2 CdA,
// gives back the table's total area at each flap angle
TEST(RocketDynamics, DragAreaMatchesFlapTable)
{
    static constexpr double SpeedMps{100.0};

    std::printf("\n%10s | %21s\n", "", "Total area (in^2)");
    std::printf("%10s | %10s %10s\n", "Flap (deg)", "table", "model");

    for (const FlapAreaRow& row : FlapAreaTable)
    {
        const double drag_n =
            drag_force_n(unit_cd_rocket(), row.angle_deg, SpeedMps);
        const double area_in2 = drag_n / (0.5 * AirDensityKgm3 * SpeedMps *
                                          SpeedMps * SquareInchesToM2);

        std::printf("%10.0f | %10.3f %10.3f\n", row.angle_deg,
                    row.total_area_in2, area_in2);

        SCOPED_TRACE(testing::Message() << row.angle_deg << " deg");
        EXPECT_NEAR(area_in2, row.total_area_in2, 0.002);
    }
    std::printf("\n");
}

// CFD values: the model's Cd, Cd = F / (1/2 rho v^2 A_body), lands within
// 10% of the CFD at each angle and speed
TEST(RocketDynamics, DragMatchesCfdTable)
{
    std::printf("\n%10s %12s | %8s %8s %8s\n", "Flap (deg)", "Speed (ft/s)",
                "CFD Cd", "model Cd", "error");

    for (const CfdRow& row : CfdTable)
    {
        const double speed_mps = row.speed_ftps * FeetToMeters;
        const double drag_n =
            drag_force_n(cfd_rocket(), row.angle_deg, speed_mps);
        const double model_cd =
            drag_n / (0.5 * AirDensityKgm3 * speed_mps * speed_mps * 12.566 *
                      SquareInchesToM2);
        const double error = (model_cd - row.cd) / row.cd;

        std::printf("%10.0f %12.0f | %8.4f %8.4f %+7.1f%%\n", row.angle_deg,
                    row.speed_ftps, row.cd, model_cd, error * 100.0);

        SCOPED_TRACE(testing::Message()
                     << row.angle_deg << " deg, " << row.speed_ftps << " ft/s");
        EXPECT_LT(std::abs(error), 0.10);
    }
    std::printf("\n");
}  // namespace