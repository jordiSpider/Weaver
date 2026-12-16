from abc import ABC, abstractmethod
from pathlib import Path
from typing import Dict, List, Set


class FunctionalOutputAnalyzer(ABC):
	@abstractmethod
	def assert_checkpoint_formats(self, output_root: Path, expected_formats: Set[str]) -> None:
		raise NotImplementedError

	@abstractmethod
	def stage_checkpoint_for_resume(
		self,
		output_root: Path,
		checkpoint_format: str,
		resume_config: Path,
	) -> None:
		raise NotImplementedError

	@abstractmethod
	def assert_habitat_domain_patch_added(
		self,
		baseline_output_root: Path,
		changed_output_root: Path,
		x: int,
		y: int,
		species_name: str,
		instar: int,
	) -> None:
		raise NotImplementedError

	@abstractmethod
	def assert_species_shocked_by_temperature_patch(
		self,
		baseline_output_root: Path,
		changed_output_root: Path,
		species_name: str,
		time_step: int,
	) -> None:
		raise NotImplementedError

	@abstractmethod
	def assert_obstacle_patch_added_in_region(
		self,
		baseline_output_root: Path,
		changed_output_root: Path,
		min_x: int,
		min_y: int,
		max_x: int,
		max_y: int,
	) -> None:
		raise NotImplementedError

	@abstractmethod
	def assert_species_population(
		self,
		output_root: Path,
		species_name: str,
		expected_count: int,
	) -> None:
		raise NotImplementedError

	@abstractmethod
	def assert_resource_species_column_added(
		self,
		baseline_output_root: Path,
		changed_output_root: Path,
		resource_species_name: str,
	) -> None:
		raise NotImplementedError

	@abstractmethod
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
		raise NotImplementedError

	@abstractmethod
	def assert_checkpoint_round_trip_equal(
		self,
		original_output_root: Path,
		restored_output_root: Path,
		checkpoint_format: str,
	) -> None:
		raise NotImplementedError

	@abstractmethod
	def assert_population_changes(
		self,
		baseline_output_root: Path,
		changed_output_root: Path,
		expected_changes: Dict[str, List[int]],
	) -> None:
		raise NotImplementedError
