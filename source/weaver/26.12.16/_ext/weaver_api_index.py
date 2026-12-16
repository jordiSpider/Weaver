"""Render the Breathe index without groups documented separately."""

from pathlib import Path
from xml.etree import ElementTree

from breathe.directives.index import DoxygenIndexDirective
from breathe.renderer.filter import AndFilter, Filter, FilterFactory
from docutils.parsers.rst.directives import unchanged_required
from sphinx.errors import SphinxError


class ExcludedCompounds(Filter):
	def __init__(self, refids):
		self.refids = refids

	def allow(self, node_stack):
		node = node_stack[0]
		return not (getattr(node, "node_type", None) == "compound" and node.refid in self.refids)


class FilteredIndexFactory(FilterFactory):
	def __init__(self, app, refids):
		super().__init__(app)
		self.refids = refids

	def create_index_filter(self, options):
		return AndFilter(super().create_index_filter(options), ExcludedCompounds(self.refids))


def excluded_group_refids(xml_dir, groups, note_dependency):
	refids = set()
	if not groups:
		return refids

	index_path = xml_dir / "index.xml"
	note_dependency(str(index_path))
	index = ElementTree.parse(index_path).getroot()
	group_refids = {
		compound.findtext("name"): compound.get("refid")
		for compound in index.findall("compound[@kind='group']")
	}
	for group in groups:
		refid = group_refids.get(group)
		if not refid:
			raise SphinxError(f"Doxygen group not found in {index_path}: {group}")
		group_path = xml_dir / f"{refid}.xml"
		note_dependency(str(group_path))
		definition = ElementTree.parse(group_path).find("compounddef")
		if definition is None:
			raise SphinxError(f"Missing Doxygen group definition: {group_path}")
		refids.add(refid)
		refids.update(entry.attrib["refid"] for entry in definition.findall("innerclass"))
		refids.update(entry.attrib["refid"] for entry in definition.findall("innernamespace"))
	return refids


class WeaverDoxygenIndex(DoxygenIndexDirective):
	option_spec = dict(DoxygenIndexDirective.option_spec, **{"exclude-groups": unchanged_required})

	@property
	def filter_factory(self):
		return FilteredIndexFactory(self.env.app, self.excluded_refids)

	def run(self):
		groups = [name.strip() for name in self.options.get("exclude-groups", "").split(",") if name.strip()]
		self.excluded_refids = set()
		if groups:
			project = self.project_info_factory.create_project_info(self.options)
			xml_dir = Path(self.env.app.confdir, project.project_path())
			self.excluded_refids = excluded_group_refids(xml_dir, groups, self.env.note_dependency)
		return super().run()


def setup(app):
	app.add_directive("weaver-doxygen-index", WeaverDoxygenIndex)
	return {"parallel_read_safe": True, "parallel_write_safe": True}
