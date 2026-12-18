#include "atmosphere.h"
#include <gtest/gtest.h>
#include <cstdio>

using namespace LBR;

namespace
{
// Unit conversions to match the "U.S Standard Atmosphere Air Properties" sheet
static constexpr double FeetToMeters{0.3048};
static constexpr double PaToPsi{1.0 / 6894.757};
static constexpr double KgM3ToSlugsFt3{1.0 / 515.379};

double kelvin_to_fahrenheit(double kelvin)
{
    return (kelvin - 273.15) * 9.0 / 5.0 + 32.0;
}

// One row of the U.S Standard Atmosphere air properties sheet
struct SheetRow
{
    double altitude_ft;
    double temperature_f;
    double pressure_psi;
    double density_slugs_ft3_e4;  // density in 10^-4 slugs/ft^3
};

// The website with air properties sheet for reference
// https://www.engineeringtoolbox.com/standard-atmosphere-d_604.html#gsc.tab=0
static constexpr SheetRow UsStandardAtmosphere[] = {
    {-5000.0, 76.84, 17.554, 27.45}, {0.0, 59.00, 14.696, 23.77},
    {5000.0, 41.17, 12.228, 20.48},  {10000.0, 23.36, 10.108, 17.56},
    {15000.0, 5.55, 8.297, 14.96},   {20000.0, -12.26, 6.759, 12.67},
    {25000.0, -30.05, 5.461, 10.66}, {30000.0, -47.83, 4.373, 8.91},
    {35000.0, -65.61, 3.468, 7.38},
};

}  // namespace

// Every row of the sheet: temperature, pressure and density at altitude,
// starting from a sea level launch pad on a standard day
TEST(Atmosphere, MatchesUsStandardAtmosphereSheet)
{
    AtmosphereConditions sea_level{};
    ASSERT_TRUE(Atmosphere::standard_atmosphere(0.0, sea_level));
    const Atmosphere atmosphere{sea_level};

    std::printf("\n%9s | %15s | %17s | %21s\n", "", "Temperature (F)",
                "Pressure (psi)", "Density (1e-4 sl/ft3)");
    std::printf("%9s | %7s %7s | %8s %8s | %10s %10s\n", "Alt (ft)", "sheet",
                "model", "sheet", "model", "sheet", "model");

    for (const SheetRow& row : UsStandardAtmosphere)
    {
        const double altitude_m = row.altitude_ft * FeetToMeters;
        AtmosphereConditions conditions{};
        double density = 0.0;
        ASSERT_TRUE(atmosphere.sim_barometer(altitude_m, conditions));
        ASSERT_TRUE(atmosphere.density_kgm3(altitude_m, density));

        const double temperature_f =
            kelvin_to_fahrenheit(conditions.temperature_k);
        const double pressure_psi = conditions.pressure_pa * PaToPsi;
        const double density_e4 = density * KgM3ToSlugsFt3 * 1e4;
        std::printf("%9.0f | %7.2f %7.2f | %8.3f %8.3f | %10.2f %10.2f\n",
                    row.altitude_ft, row.temperature_f, temperature_f,
                    row.pressure_psi, pressure_psi, row.density_slugs_ft3_e4,
                    density_e4);

        SCOPED_TRACE(testing::Message() << row.altitude_ft << " ft");
        EXPECT_NEAR(temperature_f, row.temperature_f, 0.25);
        EXPECT_NEAR(pressure_psi, row.pressure_psi, 0.015);
        EXPECT_NEAR(density_e4, row.density_slugs_ft3_e4, 0.03);
    }
    std::printf("\n");

}  // namespace LBR