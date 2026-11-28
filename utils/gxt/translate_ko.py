import concurrent.futures
import json
import pathlib
import re
import sys
import time
import urllib.parse
import urllib.request

ROOT = pathlib.Path(__file__).resolve().parents[2]
SOURCE = ROOT / 'utils/gxt/american.txt'
CACHE = ROOT / 'utils/gxt/korean-translations.json'
OUTPUT = ROOT / 'gamefiles/TEXT/korean.tsv'
LABEL = re.compile(r'^\[([^\]]+)\]')
TOKEN = re.compile(r'~[^~\r\n]*~')

def read_entries():
    lines = SOURCE.read_text(encoding='cp1252').splitlines()
    entries = {}
    for i, line in enumerate(lines):
        m = LABEL.match(line)
        if not m or m.group(1) == 'DUMMY':
            continue
        value = []
        for text in lines[i+1:]:
            if not text.strip() or LABEL.match(text) or text.lstrip().startswith('{'):
                break
            value.append(text.strip())
        if value:
            entries[m.group(1)] = ' '.join(value)
    return entries

def translate(item):
    key, source = item
    tokens = TOKEN.findall(source)
    masked = TOKEN.sub(lambda m: ' ZXQ%dQXZ ' % (tokens.index(m.group(0))), source)
    # Keep tags intact and translate one entry at a time so reordering cannot
    # assign a subtitle to the wrong key.
    query = urllib.parse.urlencode({'client':'gtx','sl':'en','tl':'ko','dt':'t','q':masked})
    url = 'https://translate.googleapis.com/translate_a/single?' + query
    for attempt in range(5):
        try:
            req = urllib.request.Request(url, headers={'User-Agent':'Mozilla/5.0'})
            with urllib.request.urlopen(req, timeout=25) as response:
                result = json.load(response)
            text = ''.join(part[0] or '' for part in result[0])
            for n, token in enumerate(tokens):
                marker = re.compile(r'ZXQ\s*%d\s*QXZ', re.I)
                text = marker.sub(token, text)
            if TOKEN.findall(text) != tokens or re.search(r'ZXQ\s*\d+\s*QXZ', text, re.I):
                raise ValueError('control token mismatch')
            return key, text.replace('\t', ' ').replace('\n', ' ').strip(), None
        except Exception as exc:
            if attempt == 4:
                return key, None, str(exc)
            time.sleep(1.0 + attempt * 2)

def main():
    entries = read_entries()
    cache = json.loads(CACHE.read_text(encoding='utf-8')) if CACHE.exists() else {}
    pending = [(key, text) for key, text in entries.items() if key not in cache]
    print('entries=%d cached=%d pending=%d' % (len(entries), len(cache), len(pending)), flush=True)
    errors = []
    with concurrent.futures.ThreadPoolExecutor(max_workers=4) as pool:
        for n, (key, translated, error) in enumerate(pool.map(translate, pending), 1):
            if error:
                errors.append((key, error))
            else:
                cache[key] = translated
            if n % 50 == 0 or n == len(pending):
                CACHE.write_text(json.dumps(cache, ensure_ascii=False, indent=2), encoding='utf-8')
                print('processed=%d/%d translated=%d errors=%d' % (n, len(pending), len(cache), len(errors)), flush=True)
    OUTPUT.write_text(''.join('%s\t%s\n' % (key, cache[key]) for key in entries if key in cache), encoding='utf-8')
    if errors:
        print('errors:', errors[:20], flush=True)
        sys.exit(1)

if __name__ == '__main__':
    main()
