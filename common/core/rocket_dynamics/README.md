# Rocket Dynamic Model

A **2D rocket dynamic model** of the rocket. 

The MPC will ues this to predict upcoming flight pattern and determine best flap angle to reach goal apogee. 


| File | What it is |
|---|---|
| 'rocket_dynamics.h' | Flap limits, four structs, the 'RocketDynamicModel' class |
| 'rocket_dynamics.cc | The physics of the rocket |
| 'rocket_dynamics_test.cc | 2 tests, checks against the flap area table and the CFD drag table |

## The physics
Each step, in order:

**1. Drag area**: body plus flaps. Flaps add drag in proportion to hwo fra they stick out into the air.
'''
CdA = Cd_body * A_body + n * Cd_flap * A_flap * sin(flap angle)
'''

**2. Drag force**: opposite the direction of motion.
'''
F_drag = 1/2 * ρ * v^2 * CdA
F_drag_a = (-1/2 * ρ * |v| * CdA) * v_x
F_drag_y = (-1/2 * ρ * |V| * CdA) * v_y
'''

**3. Thrust**: split by the tilt from vertical.
'''
F_thrust_x = T * sin(0)
F_thrust_y = T * cos(0)
'''

**4. Acceleration**, with gravity (g₀ = 9.80665 m/s²) pulling down:
```
a_x = (F_thrust_x + F_drag_x) / m
a_y = (F_thrust_y + F_drag_y) / m − g
```
 
**5. Move forward** by dt:
```
x_next = x + v * dt + 1/2 * a * dt^2
v_next = v + a * dt
t_next = t + dt
```

## How to use it
 
```cpp
#include "rocket_dynamics.h"
using namespace LBR;
 
// Fixed for the flight: body and flap drag properties
RocketDynamicModel rocket{RocketProperties{
    .rocket_coefficient_of_drag = 0.433,
    .rocket_reference_area_m2 = 0.0081,  // 12.566 in^2, 4 in body tube
    .flaps = {.count = 4,
              .reference_area_m2 = 0.0026,  // 4 in^2 per flap
              .coefficient_of_drag = 0.320,
              .angle_deg = AirbrakeRetractedDeg},
}};
 
// Changes every step: the caller keeps these
RocketVariables state{};
state.mass_kg = 20.0;
 
// Every step: time step, thrust, tilt, and air density from the atmosphere model
FlightInputs inputs{.dt_s = 0.01,
                    .thrust_n = 675.0,
                    .body_angle_deg = 0.0,
                    .air_density_kgm3 = 1.18};
 
rocket.set_flap_angle_deg(15.0);  // clamped to 0 - 30 deg
if (!rocket.step(state, inputs, state))
{
    // bad input or result, state is unchanged
}
```

## Test file
'''
cmake --build build/native --target rocket_dynamics_test
./build/native/common/core/rocket_dynamics/rocket_dynamics_test
'''