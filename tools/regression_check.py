#!/usr/bin/env python3
"""Deterministic regression test for Weaver.

Runs WeaverCLI on tests/regression/scenario with a fixed seed and compares
the numeric outputs with tests/regression/golden.

Usage:
  python tools/regression_check.py --exe bin/Windows/Release/WeaverCLI.exe
  python tools/regression_check.py --exe <exe> --update     # regenerate the reference
"""
import argparse
import json
import math
import re
import shutil
import subprocess
import struct
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SCENARIO = ROOT / "tests" / "regression" / "scenario"
GOLDEN = ROOT / "tests" / "regression" / "golden"
ACTUAL_OUTPUTS = ROOT / "build" / "regression-actual"

# Outputs determined only by the simulation (excluding times, paths, and versions).
# All outputs are compared except those containing times, paths, or versions.
EXCLUDED_FILES = {"executionTime.txt", "time_spent.txt", "versions.txt"}
EXCLUDED_DIRS = {"config"}

# Binary snapshots use a JSON reference containing decoded counts or doubles.
SNAPSHOT_SUFFIX = ".dat.json"

NUMBER = re.compile(r"^[-+]?(\d+\.?\d*|\.\d+)([eE][-+]?\d+)?$")


def run_simulation(exe, out_dir, extra_args):
	cmd = [str(exe), "--mode", "FromConfig", "--input_config", str(SCENARIO),
		   "--output_folder", str(out_dir), "--parallel", "1", "--silent"] + extra_args
	result = subprocess.run(cmd, capture_output=True, text=True)
	if result.returncode != 0:
		print(result.stdout[-2000:])
		print(result.stderr[-2000:])
		sys.exit(f"WeaverCLI exited with code {result.returncode}")
	runs = [d for d in out_dir.iterdir() if d.is_dir()]
	if len(runs) != 1:
		sys.exit(f"Expected exactly one results directory, found {len(runs)}")
	return runs[0]


def is_binary_snapshot(path):
	return path.suffix == ".dat"


def read_snapshot(path):
	data = path.read_bytes()
	if path.name.startswith("Animal_"):
		if len(data) != struct.calcsize("=I"):
			raise ValueError(f"expected one unsigned integer, found {len(data)} bytes")
		return {"kind": "uint32", "values": [struct.unpack("=I", data)[0]]}
	if len(data) % struct.calcsize("=d") != 0:
		raise ValueError(f"snapshot size {len(data)} is not a multiple of the double size")
	return {
		"kind": "float64",
		"values": [value[0] for value in struct.iter_unpack("=d", data)],
	}


def collect(base):
	# Binary snapshots use a .dat.json reference key while retaining their source path.
	files = {}
	for f in sorted(base.rglob("*")):
		if not f.is_file() or f.name == ".gitkeep" or f.name in EXCLUDED_FILES:
			continue
		rel = f.relative_to(base)
		if rel.parts[0] in EXCLUDED_DIRS:
			continue
		name = rel.as_posix()
		files[name + ".json" if is_binary_snapshot(f) else name] = f
	return files


def same_value(a, b, rtol):
	if a == b:
		return True
	if NUMBER.match(a) and NUMBER.match(b):
		return math.isclose(float(a), float(b), rel_tol=rtol, abs_tol=0.0)
	return False


def compare_file(name, actual, expected, rtol):
	if name.endswith(SNAPSHOT_SUFFIX):
		try:
			actual_snapshot = read_snapshot(actual)
			reference = json.loads(expected.read_text(encoding="utf-8"))
		except (ValueError, struct.error) as error:
			return f"{name}: invalid binary snapshot reference or data: {error}"
		if not isinstance(reference, dict) or reference.get("kind") != actual_snapshot["kind"]:
			return f"{name}: snapshot type differs from the reference"
		reference_values = reference.get("values")
		if not isinstance(reference_values, list):
			return f"{name}: snapshot reference has no values array"
		actual_values = actual_snapshot["values"]
		if len(actual_values) != len(reference_values):
			return f"{name}: {len(actual_values)} values, expected {len(reference_values)}"
		for i, (actual_value, reference_value) in enumerate(zip(actual_values, reference_values)):
			if actual_snapshot["kind"] == "uint32":
				if not isinstance(reference_value, int) or isinstance(reference_value, bool):
					return f"{name}, value {i}: invalid integer reference value"
				matches = actual_value == reference_value
			else:
				if not isinstance(reference_value, (int, float)) or isinstance(reference_value, bool):
					return f"{name}, value {i}: invalid numeric reference value"
				matches = math.isclose(actual_value, float(reference_value), rel_tol=rtol, abs_tol=0.0)
			if not matches:
				return f"{name}, value {i}: {actual_value} != {reference_value} (reference)"
		return None
	a_lines = actual.read_text(encoding="utf-8", errors="replace").splitlines()
	e_lines = expected.read_text(encoding="utf-8", errors="replace").splitlines()
	if len(a_lines) != len(e_lines):
		return f"{name}: {len(a_lines)} rows, expected {len(e_lines)}"
	header = e_lines[0].split("\t") if e_lines else []
	for i, (la, le) in enumerate(zip(a_lines, e_lines), start=1):
		if la == le:
			continue
		ca, ce = la.split("\t"), le.split("\t")
		if len(ca) != len(ce):
			return f"{name}, row {i}: {len(ca)} columns, expected {len(ce)}"
		for j, (x, y) in enumerate(zip(ca, ce)):
			if not same_value(x, y, rtol):
				col = header[j] if j < len(header) else str(j)
				return f"{name}, row {i}, column '{col}': {x} != {y} (reference)"
	return None


def main():
	ap = argparse.ArgumentParser()
	ap.add_argument("--exe", required=True)
	ap.add_argument("--update", action="store_true", help="Regenerate the reference")
	ap.add_argument("--rtol", type=float, default=1e-12, help="Relative tolerance")
	ap.add_argument("--repeat", type=int, default=1, help="Runs to check for stability")
	args, extra = ap.parse_known_args()

	exe = Path(args.exe).resolve()
	if not exe.exists():
		sys.exit(f"Executable does not exist: {exe}")

	with tempfile.TemporaryDirectory(prefix="weaver_regression_") as tmp:
		tmp = Path(tmp)
		runs = []
		for i in range(args.repeat):
			out = tmp / f"out{i}"
			out.mkdir()
			runs.append(collect(run_simulation(exe, out, extra)))

		if args.update:
			if GOLDEN.exists():
				shutil.rmtree(GOLDEN)
			for name, f in runs[0].items():
				dst = GOLDEN / name
				dst.parent.mkdir(parents=True, exist_ok=True)
				if name.endswith(SNAPSHOT_SUFFIX):
					dst.write_text(json.dumps(read_snapshot(f), indent=2, allow_nan=False) + "\n", encoding="utf-8")
				else:
					shutil.copyfile(f, dst)
			print(f"Regenerated reference with {len(runs[0])} files at {GOLDEN}")
			return 0

		expected = {p.relative_to(GOLDEN).as_posix(): p for p in sorted(GOLDEN.rglob("*")) if p.is_file()}
		if not expected:
			sys.exit(f"No reference found at {GOLDEN}; run with --update")

		errors = []
		differences = []
		for n, files in enumerate(runs):
			for name in sorted(set(files) | set(expected)):
				if name not in files:
					errors.append(f"run {n}: missing output {name}")
				elif name not in expected:
					errors.append(f"run {n}: unexpected output {name}")
					differences.append((n, name, files[name]))
				else:
					err = compare_file(name, files[name], expected[name], args.rtol)
					if err:
						errors.append(f"run {n}: {err}")
						differences.append((n, name, files[name]))

		if errors:
			print("REGRESSION DETECTED:")
			for e in errors:
				print("  " + e)
			ACTUAL_OUTPUTS.mkdir(parents=True, exist_ok=True)
			actual_dir = Path(tempfile.mkdtemp(prefix="run_", dir=ACTUAL_OUTPUTS))
			for run_number, name, actual in differences:
				output_name = name[:-len(SNAPSHOT_SUFFIX)] if name.endswith(SNAPSHOT_SUFFIX) else name
				destination = actual_dir / f"run_{run_number}" / output_name
				destination.parent.mkdir(parents=True, exist_ok=True)
				shutil.copyfile(actual, destination)
			(actual_dir / "differences.txt").write_text("\n".join(errors) + "\n", encoding="utf-8")
			print(f"Differing outputs saved to {actual_dir}")
			return 1
		print(f"OK: {len(expected)} files match the reference (rtol={args.rtol})")
		return 0


if __name__ == "__main__":
	sys.exit(main())
