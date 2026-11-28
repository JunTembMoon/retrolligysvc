import collections
import pathlib
import re

root = pathlib.Path(__file__).resolve().parents[2]
source = (root / 'utils/gxt/american.txt').read_text(encoding='cp1252').splitlines()
translated = (root / 'gamefiles/TEXT/korean.tsv').read_text(encoding='utf-8').splitlines()
keys = {}
for i, line in enumerate(source[:-1]):
    label = re.match(r'^\[([^\]]+)\]', line)
    if label:
        keys[label.group(1)] = source[i + 1]

seen = set()
errors = []
warnings = []
for number, line in enumerate(translated, 1):
    if '\t' not in line:
        errors.append((number, 'missing tab'))
        continue
    key, text = line.split('\t', 1)
    if key in seen:
        errors.append((number, key, 'duplicate'))
    seen.add(key)
    if key not in keys:
        errors.append((number, key, 'unknown key'))
        continue
    original_tags = re.findall(r'~[^~]*~', keys[key])
    translated_tags = re.findall(r'~[^~]*~', text)
    if original_tags != translated_tags:
        warnings.append((number, key, original_tags, translated_tags))
    if len(key) > 7 or not text:
        errors.append((number, key, 'invalid key or empty translation'))
print('source entries:', len(keys), 'manual translations:', len(seen))
for item in errors:
    print('ERROR', item)
for item in warnings:
    print('TAG WARNING', item)
if errors:
    raise SystemExit(1)
