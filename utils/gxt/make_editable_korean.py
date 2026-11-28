"""Make a UTF-8, three-column editing sheet from the shipped English GXT source.

Existing Korean work and the built-in menu translations are preserved.
The output is a new file; this script never overwrites the editable input.
"""
import pathlib
import re

root = pathlib.Path(__file__).resolve().parents[2]
source = root / 'utils/gxt/american.txt'
existing = root / 'gamefiles/TEXT/korean.tsv'
output = root / 'gamefiles/TEXT/korean-editable-v2.tsv'
cpp = root / 'src/text/Text.cpp'

translations = {}
pattern = re.compile(r'\{\s*"([^"]+)",\s*L"((?:\\.|[^"\\])*)"\s*\}')
for key, value in pattern.findall(cpp.read_text(encoding='utf-8')):
    translations[key] = value.encode('ascii').decode('unicode_escape')
for line in existing.read_text(encoding='utf-8-sig').splitlines():
    if not line or line.startswith('#'):
        continue
    fields = line.split('\t')
    if len(fields) >= 2:
        translations[fields[0]] = fields[-1]

lines = source.read_text(encoding='utf-8-sig').splitlines()
entries = {}
for i, line in enumerate(lines):
    match = re.match(r'^\[([^\]]+)\]', line)
    if not match or match.group(1) == 'DUMMY':
        continue
    body = []
    for following in lines[i + 1:]:
        if not following.strip() or following.lstrip().startswith(('[', '{')):
            break
        body.append(following.strip())
    if body:
        entries[match.group(1)] = ' '.join(body).replace('\t', ' ')

if output.exists():
    raise SystemExit('Output already exists; refusing to overwrite: ' + str(output))
with output.open('w', encoding='utf-8', newline='\n') as result:
    result.write('# KEY\tENGLISH ORIGINAL\tKOREAN TRANSLATION\n')
    for key, english in entries.items():
        result.write(f'{key}\t{english}\t{translations.get(key, "")}\n')
print('Original entries:', len(entries))
print('Existing Korean entries preserved:', sum(key in translations for key in entries))
print('Output:', output)
