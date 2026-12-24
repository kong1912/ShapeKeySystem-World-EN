"""Turn en/ui/ui_en.tsv into src/EnglishUI_table.inc (run after editing the TSV).
Usage: python en/ui/gen_table.py en/ui/ui_en.tsv src/EnglishUI_table.inc"""
import sys
src, dst = sys.argv[1], sys.argv[2]
rows = []
for line in open(src, encoding='utf-8').read().split('\n'):
    if not line or line.startswith('#'):
        continue
    zh, en = line.split('\t', 1)
    en = en.replace('"', '\\"')
    rows.append(f'{{L"{zh}",L"{en}"}},')
with open(dst, 'w', encoding='utf-8', newline='\n') as f:
    f.write('// Generated from en/ui/ui_en.tsv by en/ui/gen_table.py. Do not edit by hand.\n')
    f.write('\n'.join(rows) + '\n')
print(len(rows), 'rows')
