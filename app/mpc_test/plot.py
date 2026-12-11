import argparse
import csv
from pathlib import Path

import numpy as np
import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt

METERS_TO_FEET = 3.28084


def main():
    parser = argparse.ArgumentParser(
        description="Plot an mpc_sim flight: baseline vs airbrakes."
    )
    parser.add_argument("csv_file", type=Path)
    parser.add_argument("--output", type=Path, default=None)
    parser.add_argument("--title", default="MPC sim")
    args = parser.parse_args()

    columns = [
        "time_s",
        "altitude_m",
        "velocity_mps",
        "flap_deg",
        "predicted_apogee_m",
        "target_apogee_m",
    ]

    # Read the CSV, one list of rows per run (baseline, airbrake)
    runs = {}
    try:
        with args.csv_file.open(newline="", encoding="utf-8-sig") as file:
            reader = csv.DictReader(file, skipinitialspace=True)

            missing = set(columns + ["run"]) - set(reader.fieldnames or [])
            if missing:
                raise ValueError(
                    "Missing columns: " + ", ".join(sorted(missing))
                )

            for line_number, row in enumerate(reader, start=2):
                try:
                    values = [float(row[name]) for name in columns]
                except (ValueError, TypeError) as error:
                    raise ValueError(
                        f"Invalid or incomplete row at line {line_number}"
                    ) from error
                runs.setdefault(row["run"], []).append(values)
    except (OSError, ValueError) as error:
        parser.error(str(error))

    if "baseline" not in runs or "airbrake" not in runs:
        parser.error("CSV needs both a baseline and an airbrake run.")

    baseline = np.asarray(runs["baseline"], dtype=float)
    airbrake = np.asarray(runs["airbrake"], dtype=float)
    target_m = airbrake[0, 5]
    baseline_apogee_m = baseline[:, 1].max()
    airbrake_apogee_m = airbrake[:, 1].max()

    fig, axes = plt.subplots(4, 1, figsize=(10, 12), sharex=True)

    # Altitude: both flights and the target
    axes[0].plot(baseline[:, 0], baseline[:, 1], label="Baseline (no airbrakes)")
    axes[0].plot(airbrake[:, 0], airbrake[:, 1], label="With airbrakes (MPC)")
    axes[0].axhline(target_m, color="black", linestyle="--", linewidth=1,
                    label=f"Target {target_m:.0f} m")
    axes[0].set_ylabel("Altitude (m)")

    # Velocity
    axes[1].plot(baseline[:, 0], baseline[:, 2], label="Baseline")
    axes[1].plot(airbrake[:, 0], airbrake[:, 2], label="With airbrakes")
    axes[1].set_ylabel("Velocity (m/s)")

    # Flap angle the MPC commanded (after the servo speed limit)
    axes[2].plot(airbrake[:, 0], airbrake[:, 3], color="tab:orange",
                 label="Flap angle")
    axes[2].set_ylabel("Flap angle (deg)")
    axes[2].set_ylim(-1, 31)

    # How far the MPC's predicted apogee (for its chosen angle) is from the
    # target. Near 0 means the MPC expects to land on the target.
    axes[3].plot(airbrake[:, 0], airbrake[:, 4] - target_m,
                 color="tab:orange", label="Predicted apogee - target")
    axes[3].axhline(0.0, color="black", linestyle="--", linewidth=1)
    axes[3].set_ylabel("Prediction error (m)")
    axes[3].ticklabel_format(axis="y", useOffset=False)

    for ax in axes:
        ax.set_xlabel("Time (s)")
        ax.tick_params(axis="x", labelbottom=True)
        ax.set_xlim(0, max(baseline[-1, 0], airbrake[-1, 0]))
        ax.grid(True, alpha=0.3)
        ax.legend()

    miss_m = airbrake_apogee_m - target_m
    fig.suptitle(
        f"Baseline vs MPC airbrakes: {args.title}\n"
        f"Target {target_m:.0f} m | "
        f"Baseline {baseline_apogee_m:.0f} m | "
        f"Airbrakes {airbrake_apogee_m:.0f} m "
        f"(miss {miss_m:+.1f} m, {miss_m * METERS_TO_FEET:+.0f} ft)"
    )
    fig.tight_layout()

    output = args.output or args.csv_file.with_name(
        args.csv_file.stem + "_plots.png"
    )

    try:
        output.parent.mkdir(parents=True, exist_ok=True)
        fig.savefig(output, dpi=180)
    except OSError as error:
        parser.error(f"Could not save plot: {error}")
    finally:
        plt.close(fig)

    print(f"\nTarget apogee:   {target_m:.1f} m")
    print(f"Baseline apogee: {baseline_apogee_m:.1f} m")
    print(f"Airbrake apogee: {airbrake_apogee_m:.1f} m (miss {miss_m:+.1f} m)")
    print(f"Saved plot: {output}")


if __name__ == "__main__":
    main()