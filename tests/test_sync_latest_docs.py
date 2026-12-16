import json
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from scripts import SyncLatestDocs, UpdateVersionSelectors


class SyncLatestDocsTests(unittest.TestCase):
	def setUp(self):
		self.temporary = tempfile.TemporaryDirectory()
		self.addCleanup(self.temporary.cleanup)
		self.docs_root = Path(self.temporary.name)
		self.source_root = self.docs_root / "source"
		self.work_root = self.docs_root / "work"
		for product, version in (("weaver", "26.11.27"), ("weaver-manager", "1.2.1-manager")):
			product_root = self.docs_root / product
			version_root = product_root / version
			version_root.mkdir(parents=True)
			(product_root / "versions.json").write_text(json.dumps({
				"product": product,
				"latest": version,
				"versions": [{"version": version}],
			}), encoding="utf-8")
			(version_root / "index.html").write_text(f"{product} {version}", encoding="utf-8")
			(version_root / "_static").mkdir()
			(version_root / "_static" / "asset.css").write_text("asset", encoding="utf-8")

	def test_syncs_both_product_aliases_and_replaces_stale_files(self):
		for product in SyncLatestDocs.PRODUCTS:
			latest_root = self.docs_root / product / "latest"
			latest_root.mkdir()
			(latest_root / "stale.html").write_text("stale", encoding="utf-8")

		SyncLatestDocs.sync_latest_docs(self.docs_root, self.source_root, self.work_root, "en", "1")

		for product, version in (("weaver", "26.11.27"), ("weaver-manager", "1.2.1-manager")):
			latest_root = self.docs_root / product / "latest"
			self.assertEqual((latest_root / "index.html").read_text(encoding="utf-8"), f"{product} {version}")
			self.assertEqual((latest_root / "_static" / "asset.css").read_text(encoding="utf-8"), "asset")
			self.assertFalse((latest_root / "stale.html").exists())

	def test_missing_generated_latest_fails_without_replacing_alias(self):
		product_root = self.docs_root / "weaver"
		(product_root / "26.11.27" / "index.html").unlink()
		latest_root = product_root / "latest"
		latest_root.mkdir()
		(latest_root / "index.html").write_text("previous", encoding="utf-8")

		with self.assertRaises(FileNotFoundError):
			SyncLatestDocs.sync_product_latest(self.docs_root, "weaver", self.source_root, self.work_root, "en", "1")

		self.assertEqual((latest_root / "index.html").read_text(encoding="utf-8"), "previous")

	def test_catalog_latest_must_be_listed_as_a_product_version(self):
		catalog_path = self.docs_root / "weaver" / "versions.json"
		catalog = json.loads(catalog_path.read_text(encoding="utf-8"))
		catalog["latest"] = "26.11.18"
		catalog_path.write_text(json.dumps(catalog), encoding="utf-8")

		with self.assertRaisesRegex(ValueError, "not listed"):
			SyncLatestDocs.sync_product_latest(self.docs_root, "weaver", self.source_root, self.work_root, "en", "1")

	def test_builds_missing_latest_version_before_synchronizing_alias(self):
		product_root = self.docs_root / "weaver"
		version_root = product_root / "26.11.27"
		(version_root / "index.html").unlink()
		(self.source_root / "weaver" / "26.11.27").mkdir(parents=True)

		def create_generated_index(docs_root, product, version, source_root, work_root, default_language, sphinx_jobs):
			output = docs_root / product / version
			output.mkdir(parents=True, exist_ok=True)
			(output / "index.html").write_text("generated", encoding="utf-8")

		with patch.object(SyncLatestDocs, "build_version", side_effect=create_generated_index):
			SyncLatestDocs.sync_product_latest(self.docs_root, "weaver", self.source_root, self.work_root, "en", "1")

		self.assertEqual((product_root / "latest" / "index.html").read_text(encoding="utf-8"), "generated")


class VersionSelectorDirectoryTests(unittest.TestCase):
	def test_latest_alias_is_not_treated_as_a_release_directory(self):
		with tempfile.TemporaryDirectory() as temporary:
			output_root = Path(temporary)
			(output_root / "26.11.27").mkdir()
			(output_root / "latest").mkdir()

			self.assertEqual(
				[path.name for path in UpdateVersionSelectors.version_directories(output_root)],
				["26.11.27"],
			)


if __name__ == "__main__":
	unittest.main()
