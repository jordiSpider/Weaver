import argparse
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path


PRODUCTS = ("weaver", "weaver-manager")


def safe_version(value):
	if not isinstance(value, str) or not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9._+-]*", value):
		raise ValueError(f"Invalid documentation version: {value!r}")
	return value


def catalog_latest(product_root, product):
	catalog_path = product_root / "versions.json"
	if not catalog_path.is_file():
		raise FileNotFoundError(f"Release catalog not found: {catalog_path}")
	catalog = json.loads(catalog_path.read_text(encoding="utf-8"))
	if catalog.get("product") != product:
		raise ValueError(f"Unexpected product in release catalog {catalog_path}: {catalog.get('product')!r}")
	latest = safe_version(catalog.get("latest"))
	versions = {entry.get("version") for entry in catalog.get("versions", [])}
	if latest not in versions:
		raise ValueError(f"Latest version {latest!r} is not listed in {catalog_path}")
	return latest


def replace_directory(source, destination):
	destination.parent.mkdir(parents=True, exist_ok=True)
	if destination.is_symlink():
		raise ValueError(f"Refusing to replace symbolic-link latest directory: {destination}")
	if destination.exists() and not destination.is_dir():
		raise ValueError(f"Refusing to replace non-directory latest path: {destination}")
	with tempfile.TemporaryDirectory(prefix=".latest-", dir=destination.parent) as temporary:
		staging = Path(temporary) / "staged"
		shutil.copytree(source, staging)

		for staged_path in staging.rglob("*"):
			destination_path = destination / staged_path.relative_to(staging)
			if staged_path.is_dir() and destination_path.exists() and not destination_path.is_dir():
				destination_path.unlink()
			elif staged_path.is_file() and destination_path.is_dir():
				shutil.rmtree(destination_path)

		destination.mkdir(parents=True, exist_ok=True)
		shutil.copytree(staging, destination, dirs_exist_ok=True)

		staged_entries = {path.relative_to(staging) for path in staging.rglob("*")}
		for destination_path in sorted(destination.rglob("*"), key=lambda path: len(path.parts), reverse=True):
			if destination_path.relative_to(destination) in staged_entries:
				continue
			if destination_path.is_dir():
				shutil.rmtree(destination_path)
			else:
				destination_path.unlink()


def build_version(docs_root, product, version, source_root, work_root, default_language, sphinx_jobs):
	source_dir = source_root / product / version
	if not source_dir.is_dir():
		raise FileNotFoundError(f"Documentation source for {product} {version} not found: {source_dir}")

	environment = {
		**os.environ,
		"DOCS_SOURCE_ROOT": str(source_root),
		"DOCS_OUTPUT_ROOT": str(docs_root / product),
		"DOCS_WORK_ROOT": str(work_root / product),
		"DOCS_PRODUCT": product,
		"DOCS_VERSION": version,
		"DOCS_DEFAULT_LANGUAGE": default_language,
		"DOCS_CATALOG": str(docs_root / product / "versions.json"),
		"DOCS_SPHINX_JOBS": sphinx_jobs,
	}
	if product == "weaver-manager":
		environment["DOCS_WEAVER_CATALOG"] = str(docs_root / "weaver" / "versions.json")

	build_script = Path(__file__).with_name("BuildVersionedDocs.py")
	subprocess.run([sys.executable, str(build_script)], check=True, env=environment)


def sync_product_latest(docs_root, product, source_root, work_root, default_language, sphinx_jobs):
	product_root = docs_root / product
	latest = catalog_latest(product_root, product)
	if latest == "latest":
		raise ValueError(f"The catalog version for {product} cannot be named 'latest'")
	version_output = product_root / latest
	if version_output.is_symlink():
		raise ValueError(f"Refusing to build latest documentation into a symbolic link: {version_output}")
	if not (version_output / "index.html").is_file():
		build_version(docs_root, product, latest, source_root, work_root, default_language, sphinx_jobs)
	if not version_output.is_dir() or not (version_output / "index.html").is_file():
		raise FileNotFoundError(f"Generated documentation for {product} {latest} not found: {version_output}")
	replace_directory(version_output, product_root / "latest")
	print(f"Synchronized {product}/latest from {latest}")


def sync_latest_docs(docs_root, source_root, work_root, default_language, sphinx_jobs, product=None):
	products = (product,) if product else PRODUCTS
	for product in products:
		sync_product_latest(docs_root, product, source_root, work_root, default_language, sphinx_jobs)


def main():
	parser = argparse.ArgumentParser()
	parser.add_argument("--docs-root", type=Path, required=True)
	parser.add_argument("--source-root", type=Path, default=Path(__file__).resolve().parent.parent / "source")
	parser.add_argument("--work-root", type=Path, default=Path(__file__).resolve().parent.parent / "build" / "work")
	parser.add_argument("--default-language", default="en")
	parser.add_argument("--sphinx-jobs", default="1")
	parser.add_argument("--product", choices=PRODUCTS)
	args = parser.parse_args()
	sync_latest_docs(args.docs_root, args.source_root, args.work_root, args.default_language, args.sphinx_jobs, args.product)


if __name__ == "__main__":
	main()
