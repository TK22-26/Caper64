"""Build a private, offline view from successful full-ROM verification receipts."""
from __future__ import annotations

import json

from callbacks import TABLES
from project import HERE, WORK, publish_file, read, require, revisions, sha
from verification import SCHEMA


def portable_record(proof):
    require(proof['rebuilt_sha256'] == proof['input_sha256'], 'No cartridge match')
    compare = []
    for fn in proof['functions']:
        matched = fn['status'] == 'matched'
        manual = fn['status'] == 'mips'
        require(matched or manual or fn['status'] == 'assembly', 'Unknown result')
        if matched or manual:
            require(fn['target_sha256'] == fn['linked_sha256'], 'No byte match for ' + fn['name'])
        compare.append([fn['name'],fn['address'],fn['rom_offset'],fn['size'],fn['module'],matched,
                        fn['target_sha256'],fn.get('source_sha256'),fn.get('flags'),fn.get('pool'),manual])
    require(sum(row[3] for row in compare if row[5]) == proof['matching_bytes'], 'Invalid totals')
    asm_size = sum(row[3] for row in compare if row[10])
    for part in proof.get('fragments', []):
        if part['status'] == 'mips':
            require(part['target_sha256'] == part['linked_sha256'], 'Changed fragment')
            asm_size += part['size']
    require(asm_size == proof.get('assembly_bytes',0), 'Invalid assembly totals')
    require(sum(row[3] for row in compare) + sum(f['size'] for f in proof['fragments']) ==
            proof['code_bytes'], 'Invalid CPU byte count')
    audit = proof['coverage']
    require(audit['fallback_bytes'] + asm_size + proof['matching_bytes'] == proof['code_bytes']
            and audit['fallback_functions'] == sum(not r[5] and not r[10] for r in compare),
            'Inconsistent fallback totals')
    names = {r[0] for r in compare}
    callbacks = {}
    for key, record in proof.get('callbacks', {}).items():
        entries = record['entries']
        require(key in TABLES and len(entries) == TABLES[key].count and set(entries) <= names,
                'Unknown callback table or entry')
        callbacks[key] = entries
    require(sum(TABLES[k].size for k in callbacks) == audit.get('callback_from_source', 0),
            'Inconsistent callback totals')
    return {'audit': audit, 'text': proof['text_sha256'], 'assembly': asm_size, 'rows': compare,
            'callbacks': callbacks,
            'sha': proof['input_sha256'], 'id': proof['inputs_sha256'],
            'size': proof['code_bytes'], 'matched': proof['matching_bytes'],
            'gaps': sum(g['size'] for g in proof['gaps'].values() if g['kind'] == 'assembly'),
            'at': proof.get('checked_utc', '')}


def summary_svg(records):
    """Draw one square per function, grouping revisions with identical outcomes."""
    groups = {}
    for rev, record in sorted(records.items()):
        rows = tuple((row[0], 0 if row[5] else 1 if row[10] else 2) for row in record['rows'])
        groups.setdefault(rows, []).append((rev, record))

    colors = ('#65cb95', '#85c8fa', '#69627e')
    parts = []
    y = 0
    for rows, versions in groups.items():
        # The public snapshot uses only counts and colors. No names, addresses or bytes.
        kinds = [kind for _, kind in rows]
        labels = ('Matched C', 'Matched MIPS', 'ROM assembly')
        columns = 133
        height = 176 + 8 * ((len(kinds)+columns-1)//columns)
        details = []
        for rev, record in versions:
            total = record['size']
            rebuilt = record['matched'] + record['assembly']
            details.append(f'USA {rev}   {rebuilt:,} / {total:,} bytes')
        parts.append(f'<g transform="translate(0 {y})">')
        parts.append(f'<rect width="1120" height="{height}" rx="18" fill="#171625"/>')
        parts.append('<text x="28" y="45" font-size="27" font-weight="bold">N64 matching progress</text>')
        parts.append('<text x="28" y="78" fill="#c9c7df">' + '      ·      '.join(details) + '</text>')
        ratio = min((v['matched']+v['assembly'])/v['size'] for _, v in versions)
        percent = '100%' if ratio == 1 else f'{min(99.99, ratio*100):.2f}%'
        parts.append(f'<text x="1092" y="47" text-anchor="end" fill="#baf38c" '
                     f'font-size="36" font-weight="bold">{percent}</text>')
        parts.append('<text x="1092" y="78" text-anchor="end" fill="#c9c7df">CPU code from source</text>')
        for index, (color, label) in enumerate(zip(colors, labels)):
            runs = []
            for start in range(0, len(kinds), columns):
                line = kinds[start:start+columns]
                column = 0
                while column < len(line):
                    end = column + 1
                    while end < len(line) and line[end] == line[column]:
                        end += 1
                    if line[column] == index:
                        runs.append(f'M{28+8*column} {105+8*(start//columns)}h{8*(end-column)}')
                    column = end
            if runs:
                parts.append(f'<path d="{"".join(runs)}" stroke="{color}" stroke-width="6" '
                             'stroke-dasharray="6 2" fill="none"/>')
            x = 28 + (0, 210, 450)[index]
            parts.append(f'<rect x="{x}" y="{height-42}" width="14" height="14" rx="3" fill="{color}"/>')
            parts.append(f'<text x="{x+24}" y="{height-29}">{label}  {kinds.count(index):,}</text>')
        parts.append(f'<text x="1092" y="{height-29}" text-anchor="end" '
                     f'fill="#c9c7df">{len(rows):,} functions · One per tile</text>')
        parts.append('</g>')
        y += height + 12
    require(parts, 'No current results to draw')
    return (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1120 {y-12}" '
            'font-family="Segoe UI,Arial,sans-serif" font-size="18" fill="#f6f4ff" role="img">\n'
            '<title>N64 CPU matches by source language, ordered by address</title>\n'
            + '\n'.join(parts) + '\n</svg>\n')


def refresh(current):
    versions = {}
    for version in revisions():
        rev = version['revision']
        record = WORK/('us'+rev)/'verification.json'
        if record.exists():
            proof = read(record)
            # A receipt from an older version of this tool lacks the current audit.
            if proof.get('schema') != SCHEMA:
                continue
            require(proof['input_sha256'] == version['sha256'] and proof['revision']==rev,
                    'Receipt for another cartridge')
            versions[rev] = portable_record(proof)
    require(versions, 'Run the matching build first')
    current_versions = {r: v for r, v in versions.items() if v['id'] == current}
    publish_file(WORK/'Summary.svg', summary_svg(current_versions))
    report = {'versions': versions, 'current': current}
    payload = json.dumps(report, separators=(',',':')).replace('</', r'<\/')
    template = (HERE/'progress.html').read_text(encoding='utf8')
    signature = sha(template.encode('utf-8'))[:16]
    page = template.replace('/*TEMPLATE*/', signature).replace('/*CHECKS*/null',payload)
    publish_file(WORK/'Progress.html',page)
    # A tab that is already open needs to pick up layout changes as well as counts.
    update = (f'if(document.documentElement.dataset.template!=="{signature}") '
              '{location.reload()} else {window.acceptProof(' + payload + ')}\n')
    publish_file(WORK/'verified.js',update)
