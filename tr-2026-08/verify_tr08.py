"""TR-2026-08 (Rev 1.0). Offline receipt and public-fixture verifier. No site packages."""
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parent
TAG = 'TR-2026-08 (Rev 1.0)'
RECEIPT = 'tr-2026-08-receipt.json'
SOURCE = 'policy.c'
PINS = {
    "tr-2026-08-receipt.json": "bc6ad1e453263b1bbb65a2911415a19ff9dca21b91c4d69e56552510325fa7e8",
    ".gitattributes": "d60f352d0db1404c70afb4bb8b2ca3fd1c610572aa40720e8a0b7baa7885418c",
    "policy.c": "8aaa9ec1ff8e5d3d1798c4aeea756f4ef49ae371b2ca52730db8f7e202534c59",
    "README.md": "98356f9605986d08f0c89d4e5fce69c61a43675367a4d4f9d1b97ac74070512e"
}
NUMBER_PIN = '9d278e96e58eb9f8e1f25e9e19cc91286b3867caaa5648862b3ec2035506b08f'
os.environ.update(MAKEFLAGS='-j2', CARGO_BUILD_JOBS='2', RAYON_NUM_THREADS='2', OMP_NUM_THREADS='2')


def check(ok, where):
    if not ok:
        raise ValueError(where)


def exact(obj, **fields):
    for k, expected in fields.items():
        check(type(obj[k]) is type(expected) and obj[k] == expected, 'count or value mismatch: '+k)


def sha(raw):
    return hashlib.sha256(raw).hexdigest()


def read(name):
    p = ROOT/name
    check(p.is_file() and not p.is_symlink(), 'missing or unsafe '+name)
    raw = p.read_bytes()
    check(b'\r' not in raw, 'CRLF or stray CR in '+name+'. Restore the original LF bytes. Use git -c core.autocrlf=false checkout or re-extract the archive.')
    return raw


def files():
    manifest = read('SHA256SUMS.txt').decode('ascii')
    expected = set(PINS) | {Path(__file__).name}
    rows = {}
    for line in manifest.splitlines():
        h, name = line.split('  ')
        check(name in expected and name not in rows and re.fullmatch('[0-9a-f]{64}', h), 'manifest entry')
        rows[name] = h
    check(set(rows) == expected, 'manifest coverage')
    hashes = {name: sha(read(name)) for name in sorted(expected)}
    canonical = ''.join(hashes[k]+'  '+k+'\n' for k in sorted(expected))
    for name, digest in hashes.items():
        check(digest == rows[name], 'raw SHA-256 mismatch in '+name)
    check(manifest == canonical, 'manifest order or framing')
    return hashes


def numbers(obj):
    # Include the path, numeric type and value of every receipt number.
    if isinstance(obj, dict):
        return {k:numbers(v) for k,v in obj.items()}
    if isinstance(obj, list):
        return [numbers(v) for v in obj]
    return obj if type(obj) in (float, int) else None


from statistics import mean, median

TOTALS = ('paired=7/7 rows=112/112 wide=64/64 test_correct=110/112 recall=40/42 specificity=70/70 '
          'random_rejected=512/512 false_accepts=0/512 injections=128/128 relaxed=8/8')


def validate(d):
    exact(d, execution='PASS', benchmark_threads=3)
    exact(d['dataset'], train=343, validation=114, test=112)
    exact(d['relation'], logical_lut4=5, private_table_bits=80, input_flags=16, edges=160,
          endpoints=10, batches=7, rows_per_batch=16)
    exact(d['backend']['security'], draws=189, full_bound_verified=False, rate='1/4')
    exact(d['public_fixture'], cells=51, direct=5, decomposed=35, comparators=5, reduction=4, rails=2,
          nodes=31, ones=26090, states=65536, edges=524288, fault_falls=9900, suppressed=1650, mutant_ones=24440, pairs=4294967296, comparable=43046721)
    check(3**16==d['public_fixture']['comparable'] and 65536**2==d['public_fixture']['pairs'], 'ordered pairs')
    obs,agg=d['observations'],d['aggregate']
    exact(obs, status='PASS')
    fitted=obs['fit_summary']
    exact(fitted, test_correct=110, test_count=112, eval_count=1120000)
    for key,tp,tn,fp,fn,n in [('train',125,213,2,3,343),('validation',39,72,0,3,114),('test',40,70,0,2,112)]:
        exact(fitted[key],tp=tp,tn=tn,fp=fp,fn=fn)
        check(sum(fitted[key].values())==n==d['dataset'][key], 'split count')
    check(agg['test']==fitted['test'], 'test matrix')
    b=obs['batches']
    check(len(b)==7 and [r['id'] for r in b]==[f'b{i}' for i in range(7)], 'batch count or order')
    check(len(d['proof_digests'])==16 and all(re.fullmatch('[0-9a-f]{64}',h) for h in d['proof_digests'].values()), 'proof digests')
    for r in b:
        for k in ['binary','binary_verify','prime','prime_verify']:
            exact(r[k], status='PASS', proof_bytes=336336 if k.startswith('binary') else 192)
        exact(r['binary'], n=16)
        exact(r['binary_verify'], n=16)
        exact(r['binary']['shape'], fri_queries=189, fold_rounds=19, public_words=17)
        check(r['binary']['core_us']+r['binary']['fill_us']==r['binary']['prove_us'], 'prover time')
    check(sum(r['binary']['n'] for r in b)==112, 'batch coverage')
    for key,unit,scale in [('binary','us',1000),('prime','ms',1)]:
        v=key+'_verify'
        p=[r[key]['prove_'+unit]/scale for r in b]
        t=[r[v]['verify_'+unit]/scale for r in b]
        load=[r[key]['setup_us']/1000 if key=='binary' else r[key]['key_read_ms'] for r in b]
        values=dict(mean_prove_ms=mean(p),median_prove_ms=median(p),min_prove_ms=min(p),max_prove_ms=max(p),
                    mean_verify_ms=mean(t),median_verify_ms=median(t),records_s=112000/sum(p),
                    mean_prover_process_ms=mean(r[key]['wall_us'] for r in b)/1000,
                    mean_verifier_process_ms=mean(r[v]['wall_us'] for r in b)/1000,
                    mean_setup_or_key_ms=mean(load),peak_prover_rss_bytes=max(r[key]['rss_bytes'] for r in b),
                    peak_verifier_rss_bytes=max(r[v]['rss_bytes'] for r in b))
        for field,value in values.items():
            check(abs(agg[key][field]-value)<1e-8,key+' '+field)
        check(agg[key]['proof_bytes']==[b[0][key]['proof_bytes']], 'proof size')
    x,y=agg['binary'],agg['prime']
    check(round(y['mean_prove_ms']/x['mean_prove_ms'],2)==3.30 and
          round(y['mean_prover_process_ms']/x['mean_prover_process_ms'],1)==d['derived']['cold_ratio']==14.3 and
          round(x['mean_verify_ms']/y['mean_verify_ms'],2)==83.92 and
          336336/192==agg['binary_over_prime_bytes']==1751.75, 'matched ratios')
    wide=obs['wide']
    exact(wide['prover'], n=64, prove_us=210107, proof_bytes=342528, status='PASS')
    exact(wide['verifier'], n=64, verify_us=169472, proof_bytes=342528, status='PASS')
    check(round(64000000/wide['prover']['prove_us'],2)==d['derived']['wide_records_s']==304.61, 'wide rate')
    exact(obs['cert']['bdd'], domain=65536, edges=524288, nodes=31, ones=26090, lo=3556, hi=3557,
          bit=7, gate=4, monotonicity_violation='UNSAT', mutant='SAT', mutated_y=[1,0], elapsed_us=4786)
    exact(obs['cert'], n=0, prove_us=190118, proof_bytes=330160, status='PASS')
    exact(obs['policy_verify'], n=0, verify_us=181909, proof_bytes=330160, status='PASS')
    neg=obs['negative']
    exact(neg['challenge'], status='PASS', bitflip=128, wrong_circuit_root=128, wrong_input_root=128,
          wrong_output=128, random_trials=512, false_accepts=0, fixed_context=3, framing=2)
    exact(neg['injections'], status='PASS', bad_wire_constraints_rejected=128,
          two_bit_proofs_valid_under_relaxed_relation=8, nonmonotone_rehashed_rejected=True, identical_y_swap=True)
    exact(neg['alternate_control'], status='PASS')
    check(len(neg['wire_proofs'])==8 and all(r['status']=='REJECT' for r in
          neg['wire_proofs']+[neg['swap'],neg['unapproved_pin'],obs['prime_wrong_statement']]), 'separate controls')


def validate_output(lines,d):
    check(len(lines)==2 and lines[0]=='SAT 0x0DE4 -> 0x0DE5', 'fault witness')
    fixed=TAG+' PASS 51/51 LUT4 nodes=31 UNSAT=16/16 anchors=10/10 local=160/160 states=65536/65536 ones=26090 edges=524288/524288 fault_falls=9900 suppressed=1650 pairs=4294967296/4294967296 comparable=43046721 cpu_us='
    check(lines[1].startswith(fixed) and re.fullmatch(r'[0-9]+ elapsed_us=[0-9]+',lines[1][len(fixed):]), 'C11 totals')


def main():
    hashes = files()
    d = json.loads(read(RECEIPT))
    exact(d, release=TAG, report_id=TAG.split()[0], revision='1.0', platform='Modified Superintelligence')
    validate(d)
    numeric = json.dumps(numbers(d), sort_keys=True, separators=(',', ':'), allow_nan=False)
    check(sha(numeric.encode()) == NUMBER_PIN, 'numeric ledger mismatch')
    for name, pin in PINS.items():
        check(hashes[name] == pin, 'release pin mismatch in '+name)
    with tempfile.TemporaryDirectory(dir=ROOT) as work:
        binary = Path(work)/('proof.exe' if os.name == 'nt' else 'proof')
        env = dict(os.environ, TMPDIR=work, TEMP=work, TMP=work)
        subprocess.run([os.environ.get('CC','cc'), '-std=c11', '-O3', '-Wall', '-Wextra', '-Werror',
                        '-pedantic-errors', str(ROOT/SOURCE), '-o', str(binary)],
                       check=True, env=env, cwd=work, timeout=60)
        result = subprocess.run([str(binary)], check=True, capture_output=True, text=True,
                                cwd=work, env=env, timeout=30)
        check(not result.stderr, 'unexpected diagnostic')
        validate_output(result.stdout.splitlines(), d)
        print(result.stdout, end='')
    print(TAG, 'PASS receipt', TOTALS)


if __name__ == '__main__':
    try:
        main()
    except Exception as error:
        print(TAG, 'FAIL', error, file=sys.stderr)
        sys.exit(1)
