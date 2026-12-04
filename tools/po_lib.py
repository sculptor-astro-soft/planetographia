"""Lectura y escritura mínima de .po (sin polib), para tools/po_new.py."""
import re


def unq(s):
    s = s.strip()
    assert s.startswith('"') and s.endswith('"'), s
    s = s[1:-1]
    return re.sub(r'\\(.)', lambda m: {'n': '\n', 't': '\t', '"': '"', '\\': '\\'}.get(m.group(1), m.group(1)), s)


def parse(path):
    """[(msgid, msgstr, flags)] (sin la cabecera)."""
    out, cur, key = [], None, None
    for line in open(path, encoding='utf-8'):
        line = line.rstrip('\n')
        if line.startswith('msgid '):
            if cur and cur.get('msgid'):
                out.append(cur)
            cur = {'msgid': unq(line[6:]), 'msgstr': ''}
            key = 'msgid'
        elif line.startswith('msgstr '):
            cur['msgstr'] = unq(line[7:])
            key = 'msgstr'
        elif line.startswith('"') and cur is not None:
            cur[key] += unq(line)
        elif not line.strip():
            key = None
    if cur and cur.get('msgid'):
        out.append(cur)
    return out
