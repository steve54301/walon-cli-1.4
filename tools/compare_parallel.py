"""Compare walon's English->Walloon sentences with the translator's Walloon in the parallel text.
Run from the walon folder after building:  python3 tools/compare_parallel.py ./walon out.tsv
Prints a chrF score (0-100, higher = closer to the translator) and writes every sentence to out.tsv."""
import csv, re, subprocess, sys, collections, json, unicodedata
WALON = sys.argv[1] if len(sys.argv) > 1 else './walon'
OUT = sys.argv[2] if len(sys.argv) > 2 else 'compare_parallel.tsv'
rows = list(csv.reader(open('corpus.tsv'), delimiter='\t', quoting=csv.QUOTE_NONE))[1:]

def norm(s):
    s = unicodedata.normalize('NFC', s.lower()).replace('’', "'")
    s = re.sub(r"[«»—–\"!?.,;:…()]", " ", s)
    s = s.replace("'", "' ")
    return re.sub(r"\s+", " ", s).strip()

def chrf(h, r, n=4, beta=2):
    h, r = norm(h).replace(' ', '_'), norm(r).replace(' ', '_')
    ps = []; rs = []
    for k in range(1, n + 1):
        hc = collections.Counter(h[i:i+k] for i in range(len(h)-k+1))
        rc = collections.Counter(r[i:i+k] for i in range(len(r)-k+1))
        m = sum((hc & rc).values())
        if hc: ps.append(m / sum(hc.values()))
        if rc: rs.append(m / sum(rc.values()))
    if not ps or not rs: return 0.0
    p, rr = sum(ps)/len(ps), sum(rs)/len(rs)
    return 0.0 if p + rr == 0 else (1 + beta**2) * p * rr / (beta**2 * p + rr) * 100

sel = []
for i, (fr, wa, en, src) in enumerate(rows):
    e = en.strip().strip('"').strip()
    nw = len(e.split())
    if 2 <= nw <= 12 and not re.match(r"^[IVX]+\.$", e) and '…' not in e and ';' not in e and ':' not in e:
        # one clause: skip sentences joined by and/but/when/because
        if re.search(r"\b(and|but|when|because|while|if|who|which|that's|as)\b", e.lower()) and nw > 6: continue
        sel.append((i + 1, e, wa, fr))
inp = '\n'.join(e.replace('"', '') for _, e, _, _ in sel) + '\n'
res = subprocess.run([WALON, '-g', '--corpus-file', '/dev/null'], input=inp, capture_output=True, text=True)
outs = res.stdout.rstrip('\n').split('\n')
assert len(outs) == len(sel), (len(outs), len(sel))
scores = []
with open(OUT, 'w') as f:
    f.write('id\tscore\tenglish\twalon\ttranslator\tfrench\n')
    for (i, e, wa, fr), o in zip(sel, outs):
        sc = chrf(o, wa); scores.append(sc)
        f.write(f"{i}\t{sc:.1f}\t{e}\t{o}\t{wa}\t{fr}\n")
unk = sum(1 for o in outs if '[' in o)
print(f"sentences {len(sel)}  mean chrF {sum(scores)/len(scores):.1f}  with [unknown] words {unk}")
