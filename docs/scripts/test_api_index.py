import sys
import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace

from sphinx.errors import SphinxError

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "source" / "weaver" / "local" / "_ext"))
from weaver_api_index import ExcludedCompounds, excluded_group_refids


class ApiIndexTests(unittest.TestCase):
	def test_group_members_are_excluded_and_dependencies_recorded(self):
		with tempfile.TemporaryDirectory() as directory:
			xml_dir = Path(directory)
			(xml_dir / "index.xml").write_text(
				'<doxygenindex><compound kind="group" refid="group_nav">'
				'<name>navigation</name></compound></doxygenindex>', encoding="utf-8"
			)
			(xml_dir / "group_nav.xml").write_text(
				'<doxygen><compounddef><innerclass refid="class_planner">Planner</innerclass>'
				'<innerclass refid="struct_route">Route</innerclass>'
				'<innernamespace refid="namespace_bridge">Bridge</innernamespace></compounddef></doxygen>',
				encoding="utf-8",
			)
			dependencies = []
			refids = excluded_group_refids(xml_dir, ["navigation"], dependencies.append)
			self.assertEqual(refids, {"group_nav", "class_planner", "struct_route", "namespace_bridge"})
			self.assertEqual(set(dependencies), {str(xml_dir / "index.xml"), str(xml_dir / "group_nav.xml")})
			index_filter = ExcludedCompounds(refids)
			self.assertFalse(index_filter.allow([SimpleNamespace(node_type="compound", refid="class_planner")]))
			self.assertTrue(index_filter.allow([SimpleNamespace(node_type="compound", refid="class_other")]))
			self.assertTrue(index_filter.allow(["text"]))

	def test_unknown_group_fails_explicitly(self):
		with tempfile.TemporaryDirectory() as directory:
			xml_dir = Path(directory)
			(xml_dir / "index.xml").write_text("<doxygenindex/>", encoding="utf-8")
			with self.assertRaisesRegex(SphinxError, "Doxygen group not found"):
				excluded_group_refids(xml_dir, ["missing"], lambda path: None)

	def test_empty_groups_do_not_read_xml(self):
		self.assertEqual(excluded_group_refids(Path("unused"), [], lambda path: self.fail(path)), set())


if __name__ == "__main__":
	unittest.main()
