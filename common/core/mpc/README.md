# Model Predictive Controller

The MPC picks the **airbrake flap angle** that best reaches target apogee. From motor bunrout to apogee, it runs 10 times a second and predicts where the rocket will peak for different flap angles and keeps the one that hits the target.

It follows section V of the *"The Evaluation of Various Controller Architectures for an Air Brake on a High-Powered Model Rocket"*

| File | What it is |
|---|---|
| 'mpc.h' | \MPCParams' struct and the 'MPC' class|
| 'mpc.cc' | Apogee prediction and the flap angle search |

| Function | Gives | Used by |
|---|---|---|
| `predict_apogee_m(altitude, velocity, flap_angle, apogee_out)` | Predicted apogee if the flaps stay at one angle | `best_flap_angle_deg()` |
| `best_flap_angle_deg(altitude, velocity, angle_out)` | The flap angle that reaches the target apogee | Airbrake state machine |
 
## Where it fits
 
```
Barometer + IMU  ->  Kalman filter (EKF)  ->  altitude, velocity
                                                     |
                       Airbrake state machine (only during coast)
                                                     |
                                                     v
                 MPC.best_flap_angle_deg(altitude, velocity, angle)
                    uses -> Rocket Dynamic Model (step)
                    uses -> Atmosphere Model (density)
                                                     |
                                                     v
                                  flap angle  ->  servo
```

## Settings: `MPCParams`
 
| Field | Default | Meaning |
|---|---|---|
| `rocket` | | Body and flap drag properties, same struct as the rocket dynamic model |
| `burnout_mass_kg` | | Rocket mass after the fuel is burned |
| `target_apogee_m` | | Goal apogee, above the launch pad |
| `predict_dt_s` | 0.05 s | Seconds of flight per simulated step inside a prediction |
| `max_predict_steps` | 2000 | Step limit per prediction, 2000 * 0.05 = 100 s of pretend flight |
| `search_iterations` | 10 | Bisection halvings, 30 / 2^10 = about 0.03 deg accuracy |
| `flap_step_deg` | 3 deg | Flap angles the airbrake can move to: 3 = 0, 3, 6 ... 30 deg (10 steps) |

## How it works
 
**1. Predict apogee: `predict_apogee_m()`**
 
The question it answers: *if the flaps stayed at this angle until apogee, how high would the rocket go?*
 
It makes a copy of the rocket dynamic model with the flaps at that angle, starts it from the rocket's current altitude and velocity, and flies it forward with no thrust, straight up, until it stops climbing. Each 0.05 s step (paper Eq. 7-9):
```
rho     = atmosphere density at the current altitude
a_y     = -(1/2m) * rho * (n * Cd_flap * A_flap * sin(angle) + Cd_body * A_body) * v^2 - g
y_next  = y + v * dt + 1/2 * a_y * dt^2
v_next  = v + a_y * dt
```
When v <= 0, that altitude is the predicted apogee. The whole prediction takes a fraction of a millisecond.
 
**2. Search for the angle: `best_flap_angle_deg()`**
 
More flap always means more drag and a lower apogee, so a bisection search can find the angle:
 
| Case | Result |
|---|---|
| Even 0 deg falls short of the target | 0 deg, airbrakes can't add height |
| Even 30 deg overshoots the target | 30 deg, use everything |
| Otherwise | Bisection between 0 and 30 deg |
 
```
low = 0 deg, high = 30 deg
repeat search_iterations times:
    mid = (low + high) / 2
    apogee(mid) > target  ->  need more drag,  low = mid
    apogee(mid) < target  ->  need less drag,  high = mid
angle = (low + high) / 2
```
Then the angle is locked to a flap step. The MPC tries the step below and the step above the bisection's answer and keeps whichever predicts an apogee closer to the target. With 3 deg steps, an answer of 13.6 deg becomes 12 or 15.
That's 14 predictions per call: the 0 and 30 deg checks, 10 halvings, and the two neighboring steps.
Coarse steps still land on target in the sim. The MPC re-decides every 0.1 s, so if the ideal angle sits between two steps, it switches between them and the average drag comes out in between.

 
**3. Repeat with fresh data**
 
Each call starts from where the rocket really is, according to the Kalman filter. If the models are a little off (drag, mass, a warm day), the next call sees it and corrects.
 
## How to use it
 
```cpp
#include "mpc.h"
using namespace LBR;
 
const MPCParams params{.rocket = rocket_properties,
                       .burnout_mass_kg = 20.0,
                       .target_apogee_m = 1219.2};  // 4000 ft
const MPC mpc{params, atmosphere};  // atmosphere built from launch conditions
 
// Every 0.1 s during coast:
double angle = 0.0;
if (!mpc.best_flap_angle_deg(altitude_m, velocity_mps, angle))
{
    angle = AirbrakeRetractedDeg;  // prediction failed, retract the flaps
}
// send angle to the servo (flap -> servo mapping still needed)
```

## Before flight
 
- **Real rocket numbers:** mass, body Cd and area, flap area and Cd. The sim and tests use placeholders and the flap and CFD tables.
- **Flap to servo mapping:** the MPC works in flap degrees. The conversion to the servo's angle depends on the gear and hub in the airbrake design.
- **Servo speed:** the sim assumes the flaps move at 60 deg/s.

## Try it
 
The MPC has no unit test yet. To see it fly a whole simulated launch with the atmosphere and rocket dynamic models, run the sim in `app/mpc_test`:
```bash
cmake --build build/native --target mpc_test
cd build/native
./app/mpc_test/mpc_test
./app/mpc_test/mpc_test 4000 1.1
python3 ../../app/mpc_test/plot.py mpc_sim_flight.csv --title "4000 ft"

open mpc_sim_flight_plots.png
```
The sim prints the baseline and airbrake flights and how close the airbrakes got to the target. `plot.py` saves a chart of altitude, velocity, flap angle and the MPC's prediction error.