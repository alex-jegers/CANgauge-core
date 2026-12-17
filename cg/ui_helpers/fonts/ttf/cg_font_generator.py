"""Convert TTF files beside this script into LVGL font source files."""

from pathlib import Path
import shutil
import subprocess
import re


# Edit these values to control the generated sizes and bits per pixel.
FONT_SIZES = [12, 16, 22, 24, 28, 32, 36, 42, 48, 64, 72]
BPP = 4
CHAR_RANGE = "0x20-0x7F"

SCRIPT_DIR = Path(__file__).resolve().parent
OUTPUT_DIR = SCRIPT_DIR.parent
HEADER_PATH = OUTPUT_DIR / "cg_fonts.h"
GENERATED_START = "/*** GENERATED SECTION START ***/"
GENERATED_STOP = "/*** GENERATED SECTION STOP ***/"


def snake_case(value):
	value = re.sub(r"([a-z0-9])([A-Z])", r"\1_\2", value)
	value = re.sub(r"[^0-9A-Za-z]+", "_", value)
	return value.strip("_").lower()


def c_font_name(font_stem, size):
	safe_stem = snake_case(font_stem)
	return f"{safe_stem}_{size}"


def macro_name(font_stem, size):
	safe_stem = snake_case(font_stem)
	return f"CG_FONT_{safe_stem.upper()}_{size}"


def clear_generated_header():
	header = HEADER_PATH.read_text()
	pattern = re.compile(
		rf"({re.escape(GENERATED_START)}).*?({re.escape(GENERATED_STOP)})",
		re.DOTALL,
	)
	updated, replacements = pattern.subn(rf"\1\n\n\2", header)
	if replacements != 1:
		raise RuntimeError(
			f"{HEADER_PATH} must contain exactly one generated section start and stop marker"
		)
	HEADER_PATH.write_text(updated)
	return pattern


def add_generated_header_entries(entries):
	header = HEADER_PATH.read_text()
	pattern = re.compile(
		rf"({re.escape(GENERATED_START)}).*?({re.escape(GENERATED_STOP)})",
		re.DOTALL,
	)

	lines = []
	for font_name, macro in entries:
		lines.append(f"#define {macro} 1")
	lines.append("")
	for font_name, macro in entries:
		lines.append(f"#if {macro}")
		lines.append(f"LV_FONT_DECLARE({font_name})")
		lines.append("#endif")
	lines.append("")

	replacement = f"{GENERATED_START}\n\n" + "\n".join(lines) + GENERATED_STOP
	updated, replacements = pattern.subn(replacement, header)
	if replacements != 1:
		raise RuntimeError(
			f"{HEADER_PATH} must contain exactly one generated section start and stop marker"
	)
	HEADER_PATH.write_text(updated)


def main():
	lv_font_conv = shutil.which("lv_font_conv")
	if lv_font_conv is None:
		raise FileNotFoundError(
			"lv_font_conv is not installed or is not available on PATH. "
			"Install it with: npm install -g lv_font_conv"
		)

	clear_generated_header()
	entries = []
	for font_path in sorted(SCRIPT_DIR.glob("*.ttf")):
		for size in FONT_SIZES:
			font_name = c_font_name(font_path.stem, size)
			output_path = OUTPUT_DIR / f"{font_name}.c"
			macro = macro_name(font_path.stem, size)
			old_output_path = OUTPUT_DIR / f"{font_path.stem}_{size}.c"
			legacy_stem = re.sub(r"[^0-9A-Za-z]+", "_", font_path.stem).strip("_")
			legacy_output_path = OUTPUT_DIR / f"{legacy_stem}_{size}.c"
			for stale_output_path in (old_output_path, legacy_output_path):
				if stale_output_path != output_path and stale_output_path.exists():
					stale_output_path.unlink()
			subprocess.run(
				[
					lv_font_conv,
					"--font",
					str(font_path),
					"--size",
					str(size),
					"--bpp",
					str(BPP),
					"--format",
					"lvgl",
					"--range",
					CHAR_RANGE,
					"--no-compress",
					"--lv-font-name",
					font_name,
					"--output",
					str(output_path),
				],
				check=True,
			)
			entries.append((font_name, macro))

	add_generated_header_entries(entries)


if __name__ == "__main__":
	main()
