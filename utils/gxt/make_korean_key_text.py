"""Convert the existing editing sheet to one [key] text entry per line."""
import pathlib

source = pathlib.Path(r'C:\Program Files\Rockstar Games\Grand Theft Auto Vice City\TEXT\korean.tsv')
output = pathlib.Path(__file__).resolve().parents[2] / 'gamefiles/TEXT/korean-key-text.txt'
if output.exists():
    raise SystemExit('Refusing to overwrite ' + str(output))

count = 0
with source.open(encoding='utf-8-sig') as data, output.open('w', encoding='utf-8', newline='\n') as result:
    for line in data:
        line = line.rstrip('\r\n')
        if not line or line.startswith('#'):
            continue
        fields = line.split('\t', 2)
        if len(fields) != 3:
            raise ValueError('Invalid row: ' + line[:80])
        key, english, korean = fields
        # Remove the temporary display-test text inserted by this session.
        if key == 'FEP_OPT' and korean == '시험 설정':
            korean = '설정'
        result.write('[' + key + '] ' + (korean or english) + '\n')
        count += 1
print('Entries:', count)
print('Output:', output)
