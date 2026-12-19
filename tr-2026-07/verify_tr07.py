"""TR-2026-07 (Rev 1.0). Offline receipt and public-fixture verifier. No site packages."""
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parent
TAG = 'TR-2026-07 (Rev 1.0)'
RECEIPT = 'tr-2026-07-receipt.json'
SOURCE = 'collar.c'
PINS = {
    "tr-2026-07-receipt.json": "a49573502aaeb053ca8d82f081fa209444ce4bb8178f5a32447a66a076326433",
    ".gitattributes": "d60f352d0db1404c70afb4bb8b2ca3fd1c610572aa40720e8a0b7baa7885418c",
    "collar.c": "cb9e4aa15234fc1c4da483ea7597a7bcc58e5a0f4d8551a2ddd807f65704faab",
    "README.md": "3937bff6700bd7c44fa56a24cf1d658a0099656dca8674bb1275fecd63afe830"
}
NUMBER_PIN = 'fae3e2bb1cdfb3ee23b289e4b382934b1cecc3ec5c8203629dd67749f4bfdf03'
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


TOTALS = ('outputs=24576/24576 per run live48_spots=4096/4096 live16_spots=2352/2352 per arm '
          'single=250000000/250000000 pod=500000000/500000000 CDO=3584/3584 per run '
          'hardware_witnesses=6/6 per run healthy=125/128 turns=15/15 parity=14/14 '
          'near_misses=128/128 TT_prechecks=10/10 U2=4294967296/4294967296')


def validate(d):
    g = d['synthesized_collar']
    exact(g, domain_states=4294967296, synthesized_lut4_cell_count=17)
    p = g['exact_2pow32_partition_counts']
    exact(p, allow_callus_fire=522240, fallback_to_moe=1069025280, hard_deny_revoked=3225419776,
          sum=4294967296)
    check(p['sum'] == sum(v for k,v in p.items() if k != 'sum'), 'partition')
    exact(d['reported_mutants'], caught=8, total=8)
    exact(d['public_fixture'], cells=17, domain=4294967296, mutants=8, witnesses=6, miter='UNSAT')
    r = d['rapl']
    exact(r, turns=15, authorized=14, token_and_character_parity=14, counter_wraps=3, layers=61, experts=23040)
    check(r['domains'] == ['pkg0','pkg1','dram0','dram1'], 'RAPL domains')
    h,m = r['hits'],r['misses']
    exact(h, count=6, baseline_J=55319.95, measured_J=6489.13, baseline_s=181.68, measured_s=21.65)
    exact(m, count=8, baseline_J=91918.90, measured_J=92766.57, extra_guard_floors=9)
    for arm in (h,m):
        check(len(arm['ids']) == arm['count'], 'turn count')
    check(len(set(h['ids']+m['ids']+[r['denial']['id']])) == 15, 'turn coverage')
    hit,extra = h['measured_J']/h['baseline_J'],m['measured_J']/m['baseline_J']-1
    check(round(100*(1-hit),2) == h['reduction_pct'] == 88.27 and
          round(extra*100,3) == m['surcharge_pct'] == 0.922 and
          round(100*extra/(1+extra-hit),2) == r['stationary_break_even_pct'] == 1.03, 'energy arithmetic')
    exact(r['denial'], count=1, fires=0, fallbacks=0, measured_J=0.277, latency_ms=1.586)
    exact(r['near_miss'], operator_edits=64, comment_edits=64, attempts=128, rejected=128, false_accepts=0)
    hw=d['hardware']
    exact(hw, image='agfi-0c7f6dedae27b10ae', hardware_revision=4)
    exact(hw['bist'], healthy=125, blocked=3, total=128)
    for label,cards,cycles,checked in [('single',1,30633,250000000),('pod',2,30559,500000000)]:
        dev=hw[label]
        exact(dev, cards=cards)
        bw=dev['bandwidth']
        exact(bw, pod_aggregate_read_gbps=409.6*cards, pod_aggregate_write_gbps=385.506*cards, axi_resp_errors=0)
        for i in range(cards):
            check(bw[f'slot{i}_read_gbps']==409.6 and bw[f'slot{i}_write_gbps']==385.506, 'bandwidth')
        exact(dev['gemv'], int32_outputs_verified=24576, int32_bit_exact_mismatches=0,
              oncard_hot_hbm2_top8_ms=0.124, oncard_hot_hbm2_cycles=cycles, pod_ddr4_staged_gib=24.0*cards,
              hbm2_parallel_moe_channels=16, dsp48e2_parallel_mac_lanes=1024, total_dsp48e2_mac_ops=75497472)
        fix=dev['repair']
        exact(fix, buggy_miter_checked64=250000000, buggy_miter_errors64=62502863,
              repaired_pod_sharded_checks64=checked, repaired_miter_errors64=0, repaired_cdo128_matches=3584,
              repaired_cdo128_total=3584, robdd_6_canonical_witnesses_passed=6,
              single_64bit_queries_matched=4096, active_serving_bank_after_promote=1)
        check(fix['fpga_fold64_hex']==fix['cpu_fold64_hex']=='0x8af5a00d2a7370a5', 'rolling folds')
        rows=dev['holdout371']
        check(len(rows)==9 and len({(a['budget'],a['arm']) for a in rows})==9, 'holdout rows')
        for a in rows:
            exact(a, decisions=20776, true_active=154864, lossless=True)
            check(a['budget'] in (8,12,16) and a['issued']==20776*a['budget'] and
                  a['hits']+a['delta_misses']==154864 and round(100*a['hits']/154864,3)==a['recall_pct']
                  and round(100*a['hits']/a['issued'],3)==a['precision_pct'], 'holdout arithmetic')
    exact(hw['kill48'], fpga_expert_projections=0, spot_int32_checks=0, decode_mul_mat_id_calls=9081)
    exact(hw['live48'], fpga_expert_projections=283464, hbm2_expert_hits=175793, ddr4_expert_demand_reads=107671,
          spot_int32_checks=4096, spot_int32_mismatches=0, decode_mul_mat_id_calls=35433)
    arms=hw['comparison16']
    for key,hits,wall in [('S1',15507,1.0112),('B2',3567,1.6207),('DDR4',0,1.7518)]:
        a=arms[key]
        exact(a, fpga_expert_projections=24192, spot_int32_checks=2352, spot_int32_mismatches=0,
              hbm2_expert_hits=hits, ddr4_expert_demand_reads=24192-hits, fpga_exec_wall_sec=wall)
    check(set(arms)=={'S1','B2','DDR4'}, 'live arms')
    for arm in [hw['live48'], *arms.values()]:
        check(arm['hbm2_expert_hits']+arm['ddr4_expert_demand_reads']==arm['fpga_expert_projections']
              ==8*arm['decode_mul_mat_id_calls'], 'demand conservation')
    check(round(arms['DDR4']['fpga_exec_wall_sec']/arms['S1']['fpga_exec_wall_sec'],3)==1.732 and
          round(arms['DDR4']['fpga_exec_wall_sec']/(arms['S1']['fpga_exec_wall_sec']+arms['S1']['prefetch_wall_sec']),3)==1.251,
          'execution versus synchronous prefetch')
    exact(arms['B2']['hw_counters'], g1_decisions=480, g1_issued=7936, g1_mean_budget=16.533333)
    block=d['sg13g2']
    exact(block, archive_precheck_passed=10, archive_view='tile', submitted=False,
          foundry_acceptance_verified=False, single_stream_passes_both=False)
    check(len(set(block['shuttle_precheck_passed']))==10, 'TT checks')
    views=block['physical_views']
    check(views['tile']['gds_sha256']!=views['fill']['gds_sha256'], 'GDS identity')
    for key,filled,n in [('tile',False,6),('fill',True,0)]:
        v=views[key]
        exact(v, includes_density=filled, merged_markers=0, lvs_mismatches=0, klayout_lvs='match', netgen_lvs='unique match')
        exact(v['tt_layer_check'], accepted=not filled, sha256=v['gds_sha256'])
        check([len(v['standalone_deck_markers'][k]) for k in ('main','sg13g2_maximal','antenna','density')]==[0,0,0,n], 'DRC')
    exact(block['formal'], U2_domain_size=4294967296, verified_ff_transitions=342)
    tests=block['formal']['miters']
    check(len(tests)==9 and all(t['miter']=='UNSAT' for t in tests.values()), 'post-route miters')
    exact(block['binding'], matched_verilog_instances=2556, active_sites=21260, total_sites=33129)
    exact(block['simulation']['stimulus'], cycles=6434)
    check(len(block['corners'])==3 and all(c['hold_wns_ns']>0 and c['setup_wns_ns']>0
          for c in block['corners'].values()), 'timing')


def validate_output(lines,d):
    suite=d['synthesized_collar']['canonical_witness_suite']
    check(len(suite)==6 and len(lines)==15, 'witness and fault counts')
    for i,row in enumerate(suite):
        o=row['synthesized_lut4_outputs']
        code=o['allow_callus_fire']+2*o['fallback_to_moe']+4*o['hard_deny_revoked']
        check(row['exact_match'] is True and lines[i]==f"W{i+1} {row['collar_hex']} {code}", 'witness')
    for i,(gate,bit) in enumerate([(0,1),(5,8),(6,0),(8,7),(9,0),(14,15),(15,14),(16,0)]):
        m=re.fullmatch(rf'SAT gate={gate} bit={bit} x=0x([0-9A-F]{{8}}) got=([0-7]) expected=([124])',lines[6+i])
        check(m and m[2]!=m[3], 'SAT control')
    check(lines[-1]==TAG+' PASS 17/17 LUT4 miter UNSAT 4294967296/4294967296 allow=522240 fallback=1069025280 deny=3225419776 SAT=8/8 witnesses=6/6', 'C11 totals')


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
