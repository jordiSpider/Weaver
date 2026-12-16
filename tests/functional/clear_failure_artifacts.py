import argparse
import shutil
from pathlib import Path


def main():
	parser = argparse.ArgumentParser()
	parser.add_argument("--artifact-dir", required=True, type=Path)
	parser.add_argument("--build-dir", required=True, type=Path)
	args = parser.parse_args()

	if args.artifact_dir.is_symlink():
		parser.error("Failure artifact directory must not be a symbolic link")

	build_dir = args.build_dir.resolve()
	artifact_dir = args.artifact_dir.resolve()
	try:
		relative_artifact_dir = artifact_dir.relative_to(build_dir)
	except ValueError:
		parser.error("Failure artifact directory must be inside the functional test build directory")
	if not relative_artifact_dir.parts:
		parser.error("Refusing to remove the functional test build directory itself")

	if artifact_dir.exists():
		if not artifact_dir.is_dir():
			parser.error("Failure artifact path exists but is not a directory")
		shutil.rmtree(artifact_dir)

	return 0


if __name__ == "__main__":
	raise SystemExit(main())
