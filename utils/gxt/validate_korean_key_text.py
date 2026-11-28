"""Check the editable Korean key file against the extracted English GXT."""
import argparse
import collections
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[2]
DEFAULT_TRANSLATION = Path(
    r"C:\Program Files\Rockstar Games\Grand Theft Auto Vice City\TEXT\korean.txt"
)
LABEL = re.compile(r"^\[([^\]]+)\]")
ENTRY = re.compile(r"^\[([^\]]+)\] (.*)$")
TOKEN = re.compile(r"~[^~]*~")
CONTROL = re.compile(r"~k~~([^~]+)~")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--source", type=Path, default=ROOT / "utils/gxt/american.txt")
    parser.add_argument("--translation", type=Path, default=DEFAULT_TRANSLATION)
    args = parser.parse_args()

    source = args.source.read_text(encoding="utf-8-sig").splitlines()
    controller_source = (ROOT / "src/core/ControllerConfig.cpp").read_text(encoding="utf-8")
    actions = set(re.findall(r"SETACTIONNAME\((\w+)\)", controller_source))
    labels = []
    original = {}
    current_key = None
    for line in source:
        if match := LABEL.match(line):
            current_key = match.group(1)
            if current_key != "DUMMY":
                labels.append(current_key)
                original[current_key] = []
            else:
                current_key = None
        elif current_key and line.strip() and not line.lstrip().startswith("{"):
            original[current_key].append(line.strip())
    lines = args.translation.read_text(encoding="utf-8-sig").splitlines()
    entries = {}
    errors = []
    for number, line in enumerate(lines, 1):
        match = ENTRY.fullmatch(line)
        if not match:
            errors.append(f"line {number}: invalid [key] text format")
            continue
        key, value = match.groups()
        if key in entries:
            errors.append(f"line {number}: duplicate key {key}")
        if len(key) > 15:
            errors.append(f"line {number}: key too long for loader: {key}")
        if not value:
            errors.append(f"line {number}: empty text for {key}")
        if value.count("~") % 2:
            errors.append(f"line {number}: unpaired token delimiter for {key}")
        controls = CONTROL.findall(value)
        if value.count("~k~") != len(controls):
            errors.append(f"line {number}: malformed control token in {key}")
        for action in controls:
            if action not in actions:
                errors.append(f"line {number}: unknown control action {action} in {key}")
        for char in value:
            if ord(char) > 127 and not 0xAC00 <= ord(char) <= 0xD7A3:
                errors.append(f"line {number}: unsupported character U+{ord(char):04X} in {key}")
        entries[key] = value

    for key in sorted(set(labels) - entries.keys()):
        errors.append(f"missing key: {key}")
    for key in sorted(entries.keys() - set(labels)):
        errors.append(f"unknown key: {key}")
    duplicates = [key for key, count in collections.Counter(labels).items() if count > 1]
    errors.extend(f"duplicate source key: {key}" for key in duplicates)
    print(f"Source keys: {len(labels)}, translation entries: {len(entries)}")
    print(f"Paired formatting tokens: {sum(len(TOKEN.findall(value)) for value in entries.values())}")
    warnings = []
    for key in entries.keys() & original.keys():
        expected = TOKEN.findall(" ".join(original[key]))
        actual = TOKEN.findall(entries[key])
        if expected != actual:
            warnings.append((key, expected, actual))
    for key, expected, actual in sorted(warnings):
        print(f"WARNING: {key}: source tokens {expected}; translation tokens {actual}")
    for error in errors:
        print("ERROR:", error)
    if errors:
        return 1
    print("Structure, key coverage, and supported characters: OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
