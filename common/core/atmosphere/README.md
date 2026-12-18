# Atmosphere Model

Gives the air's calculated **pressure, temperature, and density** at any altitude above the launch pad or selected elevation from the pressure and temperature provided.

The rocket dynamic model needs air density for its drag force so this model is directly tied into it.

| File | What it is |
|---|---|
|'atmosphere.h' | 'AtmosphereConditions' struct and 'Atmosphere' class |
|'atmosphere.cc' | The equations and constants |
|'atmosphere_test.cc' | 1 test, checked against the U.S Standard Atmosphere sheet |

| Function | Gives | Used by |
|---|---|---|
| 'density_kgm3(altitude, density_out)' | Air density (kg/m^3) | Rocket model drag, MPC predictions |
| 'sim_barometer(altitude, conditions_out)' | Standard day launch conditions | Default before real ones are measured|

## The model: ISA troposphere

The troposphere is the lowest layer of the atmosphere, from the ground up to about 11km, rocket flight expected to stay inside troposphere. The constants come from the 1976 U.S Standard Atmosphere (NASA SP-398) and International Standard Atmosphere describes it with three rules.

| Constant | Value | Meaning |
|---|---|---|
| P₀ (sea level) | 101325 Pa | 1 atmosphere |
| T₀ (sea level) | 288.15 K | 15 °C |
| L | 0.0065 K/m | Lapse rate: air cools 6.5 °C per km climbed |
| g₀ | 9.80665 m/s² | Standard gravity |
| M₀ | 0.0289644 kg/mol | Molar mass of dry air |
| R* | 8.31432 J/(mol·K) | Universal gas constant |
| Rₛ = R*/M₀ | 287.053 J/(kg·K) | Gas constant for one kg of dry air |

** Rule 1, temperature drops in a straight line **
'''
T = T0 - L * h
'''

** Rule 2, the barometric formula. ** Pressure falls as the air gets colder and the column of air above gets lighter.
'''
P = P₀ · (T / T₀) ^ (g₀·M₀ / (R*·L))  =  P₀ · (T / T₀) ^ 5.25588
'''

** Rule 3, the ideal gas law** turns pressure and temperature into density.
'''
ρ = P / (Rₛ · T)
'''

In this code, T₀ and P₀ are the **launch conditions**, not sea level, and h is the altitude above the pad. So the model starts from the air the rocket is actually in.

## How to use it
 
```cpp
#include "atmosphere.h"
using namespace LBR;
 
// On the pad: pressure and temperature measured once, before launch
AtmosphereConditions launch_conditions{.pressure_pa = 97000.0,
                                       .temperature_k = 300.0};
 
// No measurement yet (SITL, tests, backup): standard day at the site
Atmosphere::standard_atmosphere(366.0, launch_conditions);  // 366 m = 1200 ft
 
const Atmosphere atmosphere{launch_conditions};
 
// Air density 1000 m above the pad, for the drag equation
double density = 0.0;
if (atmosphere.density_kgm3(1000.0, density))
{
    // use density
}
 
// Fake barometer reading 1000 m above the pad, for SITL
AtmosphereConditions reading{};
if (atmosphere.sim_barometer(1000.0, reading))
{
    // reading.pressure_pa, reading.temperature_k
}
```

## Test file
'''bash
cmake --build build/native --target atmosphere_test
./build/native/common/core/atmosphere/atmosphere_test
'''