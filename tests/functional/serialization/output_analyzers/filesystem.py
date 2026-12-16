import csv
import hashlib
from itertools import zip_longest
from pathlib import Path
import shutil
from typing import Dict, List, Set, Tuple

from .base import FunctionalOutputAnalyzer


FORMAT_EXTENSIONS = {
	"text": ".txt",
	"binary": ".bin",
}


class FilesystemFunctionalOutputAnalyzer(FunctionalOutputAnalyzer):
	def assert_species_population(
		self,
		output_root: Path,
		species_name: str,
		expected_count: int,
	) -> None:
		population_counts = self._species_population_counts(output_root)
		actual_count = sum(population_counts.get(species_name, {}).values())
		if actual_count != expected_count:
			raise AssertionError(
				f"Species '{species_name}' has {actual_count} individuals in the initial population; "
				f"expected {expected_count}"
			)

	def assert_resource_species_column_added(
		self,
		baseline_output_root: Path,
		changed_output_root: Path,
		resource_species_name: str,
	) -> None:
		baseline_header = self._cell_output_header(baseline_output_root)
		changed_header = self._cell_output_header(changed_output_root)
		if resource_species_name in baseline_header:
			raise AssertionError(
				f"Resource species column '{resource_species_name}' unexpectedly exists "
				f"without applying changes in {baseline_output_root}"
			)
		if resource_species_name not in changed_header:
			raise AssertionError(
				f"Resource species column '{resource_species_name}' was not added "
				f"in {changed_output_root}"
			)

	def assert_resource_species_mass_increased_in_region(
		self,
		baseline_output_root: Path,
		changed_output_root: Path,
		resource_species_name: str,
		min_x: int,
		min_y: int,
		max_x: int,
		max_y: int,
	) -> None:
		baseline_masses = self._cell_column_values(baseline_output_root, resource_species_name)
		changed_masses = self._cell_column_values(changed_output_root, resource_species_name)
		if baseline_masses.keys() != changed_masses.keys():
			raise AssertionError("Baseline and changed cell outputs contain different cell coordinates")

		patch_cells = {
			position
			for position in changed_masses
			if min_x <= position[0] < max_x and min_y <= position[1] < max_y
		}
		if not patch_cells:
			raise AssertionError(
				f"The patch region [{min_x}, {max_x}) x [{min_y}, {max_y}) "
				"contains no output cells"
			)

		unchanged_patch_cells = [
			position
			for position in patch_cells
			if changed_masses[position] <= baseline_masses[position]
		]
		if unchanged_patch_cells:
			raise AssertionError(
				f"Resource '{resource_species_name}' did not increase in all cells covered by the added patch. "
				f"Unchanged cells: {sorted(unchanged_patch_cells)[:10]}"
			)

	def assert_species_shocked_by_temperature_patch(
		self,
		baseline_output_root: Path,
		changed_output_root: Path,
		species_name: str,
		time_step: int,
	) -> None:
		baseline_start = self._species_life_stage_counts(
			baseline_output_root, "start", time_step, species_name
		)
		changed_start = self._species_life_stage_counts(
			changed_output_root, "start", time_step, species_name
		)
		baseline_end = self._species_life_stage_counts(
			baseline_output_root, "end", time_step, species_name
		)
		changed_end = self._species_life_stage_counts(
			changed_output_root, "end", time_step, species_name
		)
		if baseline_start != changed_start:
			raise AssertionError(
				f"Baseline and changed runs start with different life stages for '{species_name}': "
				f"{baseline_start} != {changed_start}"
			)
		if baseline_end.get("ACTIVE", 0) == 0 or baseline_end.get("SHOCKED", 0) != 0:
			raise AssertionError(
				f"Unchanged run did not preserve the expected active state for '{species_name}': "
				f"{baseline_end}"
			)
		if changed_end.get("ACTIVE", 0) != 0 or changed_end.get("SHOCKED", 0) == 0:
			raise AssertionError(
				f"Temperature patch did not shock all '{species_name}' individuals: {changed_end}"
			)

	def assert_obstacle_patch_added_in_region(
		self,
		baseline_output_root: Path,
		changed_output_root: Path,
		min_x: int,
		min_y: int,
		max_x: int,
		max_y: int,
	) -> None:
		baseline_flags = self._cell_column_values(baseline_output_root, "obstacle")
		changed_flags = self._cell_column_values(changed_output_root, "obstacle")
		if baseline_flags.keys() != changed_flags.keys():
			raise AssertionError("Baseline and changed cell outputs contain different cell coordinates")

		patch_cells = {
			position
			for position in changed_flags
			if min_x <= position[0] < max_x and min_y <= position[1] < max_y
		}
		if not patch_cells:
			raise AssertionError(
				f"The obstacle patch region [{min_x}, {max_x}) x [{min_y}, {max_y}) "
				"contains no output cells"
			)

		unexpected_baseline_obstacles = [
			position for position in patch_cells if baseline_flags[position] != 0.0
		]
		missing_changed_obstacles = [
			position for position in patch_cells if changed_flags[position] != 1.0
		]
		unexpected_outside_changes = [
			position
			for position in changed_flags.keys() - patch_cells
			if baseline_flags[position] != changed_flags[position]
		]
		if unexpected_baseline_obstacles or missing_changed_obstacles or unexpected_outside_changes:
			raise AssertionError(
				"Obstacle flags in the target region do not match the expected patch change. "
				f"Already blocked before: {sorted(unexpected_baseline_obstacles)[:10]}; "
				f"not blocked after: {sorted(missing_changed_obstacles)[:10]}; "
				f"changed outside target: {sorted(unexpected_outside_changes)[:10]}"
			)

	def assert_habitat_domain_patch_added(
		self,
		baseline_output_root: Path,
		changed_output_root: Path,
		x: int,
		y: int,
		species_name: str,
		instar: int,
	) -> None:
		baseline_records = self._habitat_domain_records(baseline_output_root)
		changed_records = self._habitat_domain_records(changed_output_root)
		expected_record = (x, y, species_name, instar)
		added_records = changed_records - baseline_records
		removed_records = baseline_records - changed_records
		if expected_record in baseline_records:
			raise AssertionError(
				f"Habitat-domain record {expected_record} already exists without the added patch"
			)
		if added_records != {expected_record} or removed_records:
			raise AssertionError(
				"Habitat-domain output did not change only for the target cell/species/instar. "
				f"Expected added record: {expected_record}; added: {sorted(added_records)}; "
				f"removed: {sorted(removed_records)}"
			)

	def assert_population_changes(
		self,
		baseline_output_root: Path,
		changed_output_root: Path,
		expected_changes: Dict[str, List[int]],
	) -> None:
		baseline_counts = self._species_population_counts(baseline_output_root)
		changed_counts = self._species_population_counts(changed_output_root)
		actual_changes = {}
		for species_name in set(baseline_counts) | set(changed_counts) | set(expected_changes):
			max_instar = max(
				max(baseline_counts.get(species_name, {}), default=0),
				max(changed_counts.get(species_name, {}), default=0),
				len(expected_changes.get(species_name, [])),
			)
			instar_changes = [
				changed_counts.get(species_name, {}).get(instar, 0)
				- baseline_counts.get(species_name, {}).get(instar, 0)
				for instar in range(1, max_instar + 1)
			]
			if any(instar_changes):
				actual_changes[species_name] = instar_changes
		if actual_changes != expected_changes:
			raise AssertionError(
				"Species population changes by instar differ from the configured changes.\n"
				f"Expected: {expected_changes}\n"
				f"Actual: {actual_changes}"
			)

	@classmethod
	def _habitat_domain_records(cls, output_root: Path) -> Set[Tuple[int, int, str, int]]:
		domain_output = cls._result_folder(output_root) / "habitat_domain_cells.txt"
		if not domain_output.is_file():
			raise AssertionError(f"Habitat-domain output was not created: {domain_output}")

		records = set()
		with domain_output.open(encoding="utf-8", newline="") as domain_file:
			reader = csv.DictReader(domain_file, delimiter="\t")
			required_columns = {"X", "Y", "species", "instar"}
			if reader.fieldnames is None or not required_columns.issubset(reader.fieldnames):
				raise AssertionError(
					f"Habitat-domain output needs columns {sorted(required_columns)}: {domain_output}"
				)
			for row in reader:
				try:
					record = (int(row["X"]), int(row["Y"]), row["species"], int(row["instar"]))
				except (TypeError, ValueError) as error:
					raise AssertionError(f"Invalid habitat-domain record in {domain_output}: {row}") from error
				if record in records:
					raise AssertionError(f"Duplicate habitat-domain record {record} in {domain_output}")
				records.add(record)
		return records

	@classmethod
	def _species_population_counts(cls, output_root: Path) -> Dict[str, Dict[int, int]]:
		population_snapshot = cls._animal_output_path(output_root, "start", 0)
		if not population_snapshot.is_file():
			raise AssertionError(f"Initial animal population output was not created: {population_snapshot}")

		actual_counts = {}
		with population_snapshot.open(encoding="utf-8", newline="") as population_file:
			reader = csv.DictReader(population_file, delimiter="\t")
			if reader.fieldnames is None or "species" not in reader.fieldnames or "instar" not in reader.fieldnames:
				raise AssertionError(f"Population output needs 'species' and 'instar' columns: {population_snapshot}")
			for animal in reader:
				species_name = animal["species"]
				instar = int(animal["instar"])
				species_counts = actual_counts.setdefault(species_name, {})
				species_counts[instar] = species_counts.get(instar, 0) + 1

		return actual_counts

	@classmethod
	def _species_life_stage_counts(
		cls,
		output_root: Path,
		output_phase: str,
		time_step: int,
		species_name: str,
	) -> Dict[str, int]:
		animal_snapshot = cls._animal_output_path(output_root, output_phase, time_step)
		if not animal_snapshot.is_file():
			raise AssertionError(f"Animal life-stage output was not created: {animal_snapshot}")

		life_stage_counts = {}
		with animal_snapshot.open(encoding="utf-8", newline="") as animals_file:
			reader = csv.DictReader(animals_file, delimiter="\t")
			required_columns = {"species", "state"}
			if reader.fieldnames is None or not required_columns.issubset(reader.fieldnames):
				raise AssertionError(
					f"Animal output needs columns {sorted(required_columns)}: {animal_snapshot}"
				)
			for animal in reader:
				if animal["species"] == species_name:
					state = animal["state"]
					life_stage_counts[state] = life_stage_counts.get(state, 0) + 1

		if not life_stage_counts:
			raise AssertionError(
				f"No individuals for species '{species_name}' were found in {animal_snapshot}"
			)
		return life_stage_counts

	@classmethod
	def _animal_output_path(cls, output_root: Path, output_phase: str, time_step: int) -> Path:
		return (
			cls._result_folder(output_root)
			/ f"animals_each_day_{output_phase}"
			/ f"animals_day_{time_step:010d}.txt"
		)

	@classmethod
	def _cell_output_header(cls, output_root: Path) -> Set[str]:
		cell_output = cls._cell_output_path(output_root)
		if not cell_output.is_file():
			raise AssertionError(f"Initial cell output was not created: {cell_output}")

		with cell_output.open(encoding="utf-8", newline="") as cells_file:
			header = cells_file.readline().rstrip("\r\n").split("\t")
		if not header or header == [""]:
			raise AssertionError(f"Cell output has no header: {cell_output}")
		return set(header)

	@classmethod
	def _cell_output_path(cls, output_root: Path) -> Path:
		return cls._result_folder(output_root) / "cells_each_day" / "cells_day_0000000000.txt"

	@classmethod
	def _cell_column_values(
		cls,
		output_root: Path,
		column_name: str,
	) -> Dict[Tuple[int, int], float]:
		cell_output = cls._cell_output_path(output_root)
		if not cell_output.is_file():
			raise AssertionError(f"Initial cell output was not created: {cell_output}")

		values = {}
		with cell_output.open(encoding="utf-8", newline="") as cells_file:
			reader = csv.DictReader(cells_file, delimiter="\t")
			required_columns = {"X", "Y", column_name}
			if reader.fieldnames is None or not required_columns.issubset(reader.fieldnames):
				raise AssertionError(
					f"Cell output needs columns {sorted(required_columns)}: {cell_output}"
				)
			for cell in reader:
				try:
					position = (int(cell["X"]), int(cell["Y"]))
					value = float(cell[column_name])
				except (TypeError, ValueError) as error:
					raise AssertionError(f"Invalid cell coordinates or value for '{column_name}' in {cell_output}") from error
				if position in values:
					raise AssertionError(f"Duplicate cell coordinate {position} in {cell_output}")
				values[position] = value
		return values

	def assert_checkpoint_formats(self, output_root: Path, expected_formats: Set[str]) -> None:
		unknown_formats = expected_formats.difference(FORMAT_EXTENSIONS)
		if unknown_formats:
			raise ValueError(f"Unknown checkpoint formats: {sorted(unknown_formats)}")

		checkpoint_files = self._checkpoint_files(output_root)
		missing_formats = {
			checkpoint_format
			for checkpoint_format, extension in FORMAT_EXTENSIONS.items()
			if checkpoint_format in expected_formats
			and not any(path.suffix.lower() == extension for path in checkpoint_files)
		}
		if missing_formats:
			expected_extensions = [
				FORMAT_EXTENSIONS[checkpoint_format]
				for checkpoint_format in sorted(missing_formats)
			]
			raise AssertionError(
				f"No non-empty checkpoint file with extension {expected_extensions} "
				f"was produced under {output_root}"
			)

	def stage_checkpoint_for_resume(
		self,
		output_root: Path,
		checkpoint_format: str,
		resume_config: Path,
	) -> None:
		if checkpoint_format not in FORMAT_EXTENSIONS:
			raise ValueError(f"Unknown checkpoint format: {checkpoint_format}")

		checkpoint_to_resume = self._initial_checkpoint(output_root, checkpoint_format)

		resume_checkpoint_folder = resume_config / "checkpoint"
		if resume_checkpoint_folder.exists():
			if resume_checkpoint_folder.is_dir():
				shutil.rmtree(resume_checkpoint_folder)
			else:
				resume_checkpoint_folder.unlink()
		resume_checkpoint_folder.mkdir()
		shutil.copy2(checkpoint_to_resume, resume_checkpoint_folder / checkpoint_to_resume.name)

	def assert_checkpoint_round_trip_equal(
		self,
		original_output_root: Path,
		restored_output_root: Path,
		checkpoint_format: str,
	) -> None:
		if checkpoint_format not in FORMAT_EXTENSIONS:
			raise ValueError(f"Unknown checkpoint format: {checkpoint_format}")

		original_checkpoint = self._initial_checkpoint(original_output_root, checkpoint_format)
		restored_checkpoint = self._initial_checkpoint(restored_output_root, checkpoint_format)
		original_trace = self._serialization_trace_path(original_checkpoint)
		restored_trace = self._serialization_trace_path(restored_checkpoint)
		missing_traces = [path for path in (original_trace, restored_trace) if not path.is_file()]
		if missing_traces:
			raise AssertionError(
				"Serialization trace was not created for checkpoint round-trip: "
				+ ", ".join(str(path) for path in missing_traces)
			)
		trace_difference = self._first_trace_difference(original_trace, restored_trace)
		original_data = original_checkpoint.read_bytes()
		restored_data = restored_checkpoint.read_bytes()
		if original_data == restored_data:
			if trace_difference is not None:
				line_number, original_line, restored_line = trace_difference
				raise AssertionError(
					"Checkpoint bytes match, but serialization traces differ at record "
					f"{line_number}:\nOriginal: {original_line!r}\nRestored: {restored_line!r}"
				)
			return

		first_difference = next(
			(index for index, (original_byte, restored_byte) in enumerate(zip(original_data, restored_data))
			 if original_byte != restored_byte),
			min(len(original_data), len(restored_data)),
		)
		message = (
			"Checkpoint round-trip bytes differ.\n"
			f"Original: {original_checkpoint} ({len(original_data)} bytes, "
			f"sha256={hashlib.sha256(original_data).hexdigest()})\n"
			f"Restored: {restored_checkpoint} ({len(restored_data)} bytes, "
			f"sha256={hashlib.sha256(restored_data).hexdigest()})\n"
			f"First differing byte offset: {first_difference}"
		)
		original_field = self._serialization_trace_field_at_offset(original_trace, first_difference)
		restored_field = self._serialization_trace_field_at_offset(restored_trace, first_difference)
		message += (
			f"\nOriginal serialized field: {original_field}"
			f"\nRestored serialized field: {restored_field}"
		)
		if trace_difference is not None:
			line_number, original_line, restored_line = trace_difference
			message += (
				f"\nFirst differing serialization trace record {line_number}:"
				f"\nOriginal: {original_line!r}\nRestored: {restored_line!r}"
			)
		if checkpoint_format == "text":
			message += (
				f"\nOriginal text context: {self._checkpoint_text_context(original_data, first_difference)}"
				f"\nRestored text context: {self._checkpoint_text_context(restored_data, first_difference)}"
				f"\nOriginal raw byte context: {self._checkpoint_byte_context(original_data, first_difference)}"
				f"\nRestored raw byte context: {self._checkpoint_byte_context(restored_data, first_difference)}"
			)
		else:
			message += (
				f"\nOriginal byte context: {self._checkpoint_byte_context(original_data, first_difference)}"
				f"\nRestored byte context: {self._checkpoint_byte_context(restored_data, first_difference)}"
			)
		raise AssertionError(message)

	@staticmethod
	def _serialization_trace_path(checkpoint_path: Path) -> Path:
		return checkpoint_path.with_name(checkpoint_path.name + ".trace.tsv")

	@staticmethod
	def _first_trace_difference(original_trace: Path, restored_trace: Path):
		missing_line = object()
		with original_trace.open(encoding="utf-8") as original_file, restored_trace.open(
			encoding="utf-8"
		) as restored_file:
			for record_number, (original_line, restored_line) in enumerate(
				zip_longest(original_file, restored_file, fillvalue=missing_line), start=1
			):
				if original_line != restored_line:
					return (
						record_number,
						None if original_line is missing_line else original_line.rstrip("\n"),
						None if restored_line is missing_line else restored_line.rstrip("\n"),
					)
		return None

	@staticmethod
	def _serialization_trace_field_at_offset(trace_path: Path, offset: int) -> str:
		matching_field = None
		matching_width = None
		with trace_path.open(encoding="utf-8") as trace_file:
			next(trace_file, None)
			for trace_record in trace_file:
				columns = trace_record.rstrip("\n").split("\t", maxsplit=5)
				if len(columns) != 6:
					continue
				try:
					start = int(columns[1])
					end = int(columns[2])
					line = int(columns[4])
				except ValueError:
					continue
				if start <= offset < end:
					width = end - start
					if matching_width is None or width < matching_width:
						matching_width = width
						matching_field = (
							f"{columns[3]}:{line} field '{columns[5]}' "
							f"covering bytes [{start}, {end})"
						)
		return matching_field or "no instrumented field covers this byte (possibly archive metadata)"

	@staticmethod
	def _checkpoint_text_context(data: bytes, offset: int) -> str:
		line_start = data.rfind(b"\n", 0, offset) + 1
		line_end = data.find(b"\n", offset)
		if line_end == -1:
			line_end = len(data)
		line_number = data.count(b"\n", 0, line_start) + 1
		column = offset - line_start
		line = data[line_start:line_end]
		context_start = max(0, column - 80)
		context_end = min(len(line), column + 160)
		snippet = line[context_start:context_end].decode("utf-8", errors="replace")
		if context_start:
			snippet = "..." + snippet
		if context_end < len(line):
			snippet += "..."
		return f"line {line_number}, column {column + 1}: {snippet!r}"

	@staticmethod
	def _checkpoint_byte_context(data: bytes, offset: int) -> str:
		context_start = max(0, offset - 16)
		context_end = min(len(data), offset + 17)
		return f"[{context_start}:{context_end}] {data[context_start:context_end].hex(' ')}"

	@staticmethod
	def _result_folder(output_root: Path) -> Path:
		result_folders = [path for path in output_root.iterdir() if path.is_dir()]
		if len(result_folders) != 1:
			raise AssertionError(
				f"Expected one Weaver result folder under {output_root}, "
				f"found {len(result_folders)}"
			)
		return result_folders[0]

	@classmethod
	def _checkpoint_files(cls, output_root: Path):
		checkpoint_folder = cls._result_folder(output_root) / "checkpoints"
		if not checkpoint_folder.is_dir():
			raise AssertionError(f"Checkpoint output folder was not created: {checkpoint_folder}")

		return [
			path
			for path in checkpoint_folder.iterdir()
			if path.is_file() and path.stat().st_size > 0
		]

	def _checkpoint_files_for_format(self, output_root: Path, checkpoint_format: str):
		extension = FORMAT_EXTENSIONS[checkpoint_format]
		return [
			path for path in self._checkpoint_files(output_root)
			if path.suffix.lower() == extension
		]

	def _initial_checkpoint(self, output_root: Path, checkpoint_format: str) -> Path:
		checkpoint_files = self._checkpoint_files_for_format(output_root, checkpoint_format)
		initial_checkpoints = [
			path for path in checkpoint_files if path.stem.endswith("_initial")
		]
		if not initial_checkpoints:
			raise AssertionError(
				f"No non-empty initial {checkpoint_format} checkpoint is available under {output_root}"
			)
		return sorted(initial_checkpoints, key=lambda path: path.name)[0]
