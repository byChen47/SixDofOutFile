#!/usr/bin/env python3
"""
Plot six-DoF motion data exported by SixDofOutFile.

Supported input:
- BodyMotion.dat / BodyMotion.csv
- BodyVelocity.dat / BodyVelocity.csv

Supported plot styles:
- separate: one figure per degree of freedom
- overlay: multiple degrees of freedom on one axes
- subplots: multiple degrees of freedom on one figure with stacked subplots
"""

from __future__ import annotations

import argparse
import csv
from pathlib import Path
from typing import Dict, Iterable, List, Sequence

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt


MOTION_COLUMNS = [
    "Time",
    "X",
    "Y",
    "Z",
    "Surge",
    "Sway",
    "Heave",
    "Roll",
    "Pitch",
    "Yaw",
]

VELOCITY_COLUMNS = [
    "Time",
    "Ux",
    "Uy",
    "Uz",
    "OmegaX",
    "OmegaY",
    "OmegaZ",
]

ALL_FIELDS = [
    "X",
    "Y",
    "Z",
    "Surge",
    "Sway",
    "Heave",
    "Roll",
    "Pitch",
    "Yaw",
    "Ux",
    "Uy",
    "Uz",
    "OmegaX",
    "OmegaY",
    "OmegaZ",
]

FIELD_GROUPS = {
    "position": ["X", "Y", "Z"],
    "displacement": ["Surge", "Sway", "Heave"],
    "rotation": ["Roll", "Pitch", "Yaw"],
    "velocity": ["Ux", "Uy", "Uz"],
    "angularVelocity": ["OmegaX", "OmegaY", "OmegaZ"],
    "motion": ["X", "Y", "Z", "Surge", "Sway", "Heave", "Roll", "Pitch", "Yaw"],
    "all": ALL_FIELDS,
}

FIELD_LABELS = {
    "X": "X",
    "Y": "Y",
    "Z": "Z",
    "Surge": "Surge",
    "Sway": "Sway",
    "Heave": "Heave",
    "Roll": "Roll",
    "Pitch": "Pitch",
    "Yaw": "Yaw",
    "Ux": "Ux",
    "Uy": "Uy",
    "Uz": "Uz",
    "OmegaX": "OmegaX",
    "OmegaY": "OmegaY",
    "OmegaZ": "OmegaZ",
}


def detect_columns(path: Path) -> List[str]:
    with path.open("r", encoding="utf-8") as handle:
        first_line = handle.readline().strip()

    if path.suffix.lower() == ".csv" or "," in first_line:
        tokens = [item.strip() for item in first_line.lstrip("#").split(",")]
    else:
        tokens = first_line.lstrip("#").split()

    if tokens == MOTION_COLUMNS:
        return MOTION_COLUMNS

    if tokens == VELOCITY_COLUMNS:
        return VELOCITY_COLUMNS

    raise ValueError(f"Unsupported header in {path}: {first_line}")


def first_line_is_csv(path: Path) -> bool:
    with path.open("r", encoding="utf-8") as handle:
        first_line = handle.readline().strip()
    return path.suffix.lower() == ".csv" or "," in first_line


def read_table(path: Path) -> Dict[str, List[float]]:
    columns = detect_columns(path)
    data = {name: [] for name in columns}
    is_csv = first_line_is_csv(path)

    with path.open("r", encoding="utf-8") as handle:
        if is_csv:
            reader = csv.DictReader(handle)
            for row in reader:
                for name in columns:
                    data[name].append(float(row[name]))
        else:
            for raw_line in handle:
                line = raw_line.strip()
                if not line or line.startswith("#"):
                    continue

                values = line.split()
                if len(values) != len(columns):
                    raise ValueError(
                        f"Column count mismatch in {path}: expected {len(columns)}, got {len(values)}"
                    )

                for name, value in zip(columns, values):
                    data[name].append(float(value))

    return data


def merge_data(files: Sequence[Path]) -> Dict[str, List[float]]:
    merged: Dict[str, List[float]] = {}

    for path in files:
        table = read_table(path)
        time_values = table["Time"]

        if "Time" in merged:
            if merged["Time"] != time_values:
                raise ValueError(f"Time column mismatch in {path}")
        else:
            merged["Time"] = time_values

        for key, values in table.items():
            if key == "Time":
                continue
            merged[key] = values

    return merged


def parse_fields(field_text: str) -> List[str]:
    fields = [item.strip() for item in field_text.split(",") if item.strip()]
    invalid = [field for field in fields if field not in ALL_FIELDS]
    if invalid:
        raise ValueError(f"Unsupported field(s): {', '.join(invalid)}")
    return fields


def resolve_fields(group: str | None, fields_text: str | None) -> List[str]:
    if fields_text:
        return parse_fields(fields_text)

    if group:
        try:
            return FIELD_GROUPS[group]
        except KeyError as exc:
            valid = ", ".join(FIELD_GROUPS)
            raise ValueError(f"Unsupported group '{group}'. Valid groups: {valid}") from exc

    return FIELD_GROUPS["all"]


def existing_paths(paths: Iterable[Path]) -> List[Path]:
    return [path for path in paths if path.exists()]


def auto_input_files(base_dir: Path) -> List[Path]:
    motion_candidates = [
        base_dir / "BodyMotion.csv",
        base_dir / "BodyMotion.dat",
    ]
    velocity_candidates = [
        base_dir / "BodyVelocity.csv",
        base_dir / "BodyVelocity.dat",
    ]

    found = []
    found.extend(existing_paths(motion_candidates)[:1])
    found.extend(existing_paths(velocity_candidates)[:1])

    if not found:
        raise FileNotFoundError(
            "No input files found. Please provide --motion and/or --velocity explicitly."
        )
    return found


def auto_ylabel(field: str) -> str:
    if field in {"Roll", "Pitch", "Yaw"}:
        return f"{FIELD_LABELS[field]} (deg or rad)"
    if field in {"OmegaX", "OmegaY", "OmegaZ"}:
        return f"{FIELD_LABELS[field]} (rad/s)"
    if field in {"Ux", "Uy", "Uz"}:
        return f"{FIELD_LABELS[field]} (m/s)"
    return f"{FIELD_LABELS[field]} (m)"


def save_separate_plots(data: Dict[str, List[float]], fields: Sequence[str], out_dir: Path) -> None:
    for field in fields:
        fig, ax = plt.subplots(figsize=(9, 5))
        ax.plot(data["Time"], data[field], linewidth=1.5)
        ax.set_xlabel("Time")
        ax.set_ylabel(auto_ylabel(field))
        ax.set_title(field)
        ax.grid(True, linestyle="--", alpha=0.4)
        fig.tight_layout()
        fig.savefig(out_dir / f"{field}.png", dpi=200)
        plt.close(fig)


def save_overlay_plot(data: Dict[str, List[float]], fields: Sequence[str], out_dir: Path, name: str) -> None:
    fig, ax = plt.subplots(figsize=(10, 6))
    for field in fields:
        ax.plot(data["Time"], data[field], linewidth=1.5, label=field)
    ax.set_xlabel("Time")
    ax.set_ylabel("Value")
    ax.set_title(name)
    ax.grid(True, linestyle="--", alpha=0.4)
    ax.legend()
    fig.tight_layout()
    fig.savefig(out_dir / f"{name}.png", dpi=200)
    plt.close(fig)


def save_subplot_figure(data: Dict[str, List[float]], fields: Sequence[str], out_dir: Path, name: str) -> None:
    fig, axes = plt.subplots(len(fields), 1, figsize=(10, 3 * len(fields)), sharex=True)
    if len(fields) == 1:
        axes = [axes]

    for ax, field in zip(axes, fields):
        ax.plot(data["Time"], data[field], linewidth=1.5)
        ax.set_ylabel(auto_ylabel(field))
        ax.set_title(field)
        ax.grid(True, linestyle="--", alpha=0.4)

    axes[-1].set_xlabel("Time")
    fig.tight_layout()
    fig.savefig(out_dir / f"{name}.png", dpi=200)
    plt.close(fig)


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description="Read SixDofOutFile data and generate plots."
    )
    parser.add_argument("--motion", type=Path, help="Path to BodyMotion.dat or BodyMotion.csv")
    parser.add_argument("--velocity", type=Path, help="Path to BodyVelocity.dat or BodyVelocity.csv")
    parser.add_argument(
        "--group",
        default="all",
        help=(
            "Predefined field group: "
            + ", ".join(FIELD_GROUPS.keys())
            + ". Ignored when --fields is provided."
        ),
    )
    parser.add_argument(
        "--fields",
        help="Comma-separated fields, for example: Surge,Sway,Heave or Roll,Pitch,Yaw",
    )
    parser.add_argument(
        "--style",
        choices=["separate", "overlay", "subplots"],
        default="separate",
        help="Plot style",
    )
    parser.add_argument(
        "--output-dir",
        type=Path,
        default=Path("plots"),
        help="Directory to store output images",
    )
    parser.add_argument(
        "--name",
        default="sixdof_plot",
        help="Base filename for overlay/subplots output",
    )
    return parser


def main() -> None:
    args = build_parser().parse_args()

    input_files = existing_paths([path for path in [args.motion, args.velocity] if path is not None])
    if not input_files:
        input_files = auto_input_files(Path.cwd())

    data = merge_data(input_files)
    fields = resolve_fields(args.group, args.fields)
    missing = [field for field in fields if field not in data]
    if missing:
        raise ValueError(
            "Requested field(s) not found in input files: " + ", ".join(missing)
        )

    args.output_dir.mkdir(parents=True, exist_ok=True)

    if args.style == "separate":
        save_separate_plots(data, fields, args.output_dir)
    elif args.style == "overlay":
        save_overlay_plot(data, fields, args.output_dir, args.name)
    else:
        save_subplot_figure(data, fields, args.output_dir, args.name)

    print(f"Saved plot(s) to: {args.output_dir.resolve()}")


if __name__ == "__main__":
    main()
