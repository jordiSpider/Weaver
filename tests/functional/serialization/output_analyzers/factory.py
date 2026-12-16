from .filesystem import FilesystemFunctionalOutputAnalyzer


def create_output_analyzer(name):
	if name == "filesystem":
		return FilesystemFunctionalOutputAnalyzer()
	raise ValueError(f"Unsupported functional-test output analyzer: {name}")