import argparse
import html
import json
from pathlib import Path


def main():
	parser = argparse.ArgumentParser(
		description="Build a serialization-function coverage report from gcovr JSON."
	)
	parser.add_argument("input_json", type=Path)
	parser.add_argument("summary_json", type=Path)
	parser.add_argument("html_report", type=Path)
	args = parser.parse_args()

	with args.input_json.open(encoding="utf-8") as coverage_file:
		report = json.load(coverage_file)

	functions = []
	for source_file in report.get("files", []):
		source_path = source_file.get("file", "")
		for function in source_file.get("functions", []):
			name = function.get("demangled_name") or function.get("name", "")
			function_symbol = name.split("(", 1)[0].lower()
			if "::serialize" not in function_symbol and "::deserialize" not in function_symbol:
				continue

			execution_count = int(function.get("execution_count", 0))
			functions.append({
				"file": source_path,
				"name": name,
				"line": function.get("lineno", function.get("start_line")),
				"execution_count": execution_count,
				"covered": execution_count > 0,
			})

	if not functions:
		raise SystemExit("No serialization functions found in the gcovr JSON report.")

	functions.sort(key=lambda function: (function["file"], function["line"] or 0, function["name"]))
	covered_count = sum(function["covered"] for function in functions)
	total_count = len(functions)
	percentage = 100.0 * covered_count / total_count
	summary = {
		"metric": "serialization function coverage",
		"covered_functions": covered_count,
		"total_functions": total_count,
		"coverage_percent": round(percentage, 2),
		"functions": functions,
	}

	args.summary_json.parent.mkdir(parents=True, exist_ok=True)
	args.summary_json.write_text(json.dumps(summary, indent=2) + "\n", encoding="utf-8")

	rows = []
	for function in functions:
		status = "covered" if function["covered"] else "not covered"
		line = "" if function["line"] is None else str(function["line"])
		rows.append(
			"<tr><td>{}</td><td>{}</td><td>{}</td><td>{}</td><td>{}</td></tr>".format(
				html.escape(function["file"]),
				html.escape(function["name"]),
				html.escape(line),
				function["execution_count"],
				status,
			)
		)

	document = """<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<title>Serialization function coverage</title>
<style>
body {{ font-family: sans-serif; margin: 2rem; }}
table {{ border-collapse: collapse; width: 100%; }}
th, td {{ border: 1px solid #ccc; padding: 0.4rem; text-align: left; }}
th {{ background: #eee; }}
.coverage {{ font-weight: bold; }}
</style>
</head>
<body>
<h1>Serialization function coverage</h1>
<p class="coverage">Covered: {covered} / {total} functions ({percentage:.2f}%)</p>
<table>
<thead><tr><th>File</th><th>Function</th><th>Line</th><th>Calls</th><th>Status</th></tr></thead>
<tbody>{rows}</tbody>
</table>
</body>
</html>
""".format(
		covered=covered_count,
		total=total_count,
		percentage=percentage,
		rows="\n".join(rows),
	)
	args.html_report.parent.mkdir(parents=True, exist_ok=True)
	args.html_report.write_text(document, encoding="utf-8")

	print(f"Serialization function coverage: {covered_count}/{total_count} ({percentage:.2f}%)")


if __name__ == "__main__":
	main()
