"""Time or audit one-dispatch Rolling Fire Replay2 arms without touching prior trials."""

import argparse
import csv
import json
from pathlib import Path
import subprocess
import sys

from build_replay import HERE, ROOT, EXE, MASK_SHA, sha, verify_banks

sys.path.insert(0, str(HERE.with_name('pyro-corrector-profile')))
from measure_corrector import MASK, PROBE, qualify, solver_stats, wait_for_idle_gpu

ARMS = ('generic', 'dedicated')
ICD = '/usr/share/vulkan/icd.d/nvidia_icd.json'
CHECKPOINTS = (178, 478, 646, 660)


def command(arm, ticks, audit, validation=False):
    env = ['env', f'VK_DRIVER_FILES={ICD}', f'VK_ICD_FILENAMES={ICD}']
    if validation:
        env.extend(('VK_LAYER_VALIDATE_SYNC=1', 'CUBEY_VALIDATE_PREDICTOR=1'))
    bank = HERE / 'banks' / arm
    return [*env, str(EXE), str(bank), str(MASK), str(ticks), 'off', 'split', str(int(audit))]


def verify_selected(stderr, arm):
    if (f'predictor={arm}\n' not in stderr or 'corrector=dedicated\n' not in stderr
            or 'NVIDIA GeForce RTX 5070 Ti' not in stderr):
        raise RuntimeError(f'Wrong GPU, predictor, or corrector route on {arm}')


def fields(stderr, ticks):
    parsed = [tuple(map(int, line.split(',')[1:])) for line in stderr.splitlines()
              if line.startswith('snapshot,')]
    if tuple(row[0] for row in parsed) != tuple(ticks) or any(len(row) != 7 for row in parsed):
        raise ValueError('Expected a raw digest for each requested field checkpoint')
    return {str(row[0]):row[1:] for row in parsed}


def validate(folder, arm, audit_ticks=24):
    folder.mkdir(exist_ok=False)
    path, diagnostics = folder / 'run.log', folder / 'stderr.log'
    args = command(arm, audit_ticks, True, True)
    with path.open('w') as out, diagnostics.open('w') as err:
        subprocess.run(['rtk','proxy',*args], cwd=ROOT, stdout=out, stderr=err, check=True)
    stderr = diagnostics.read_text()
    verify_selected(stderr, arm)
    with path.open(newline='') as stream:
        if [int(row['tick']) for row in csv.DictReader(stream)] != list(range(1, audit_ticks + 1)):
            raise ValueError('Validation run did not reach every requested step')
    checked = audit_ticks in (178, 478, 646, 660)
    audit_points = [tick for tick in CHECKPOINTS if tick <= audit_ticks]
    if not checked:
        audit_points.append(audit_ticks)
    clean = ('Vulkan validation required\n' in stderr
             and 'SYNC-HAZARD' not in stderr and 'vulkan validation error:' not in stderr)
    (folder/'qualification.json').write_text(json.dumps({'kind':'validation','arm':arm,
        'passed':clean,'ticks':audit_ticks,'fields':fields(stderr,audit_points),
        'command':args,'log_sha256':sha(diagnostics)}, indent=2) + '\n')
    if not clean:
        raise RuntimeError(f'Vulkan validation did not pass in {diagnostics}')
    print(f'{folder.name} · Vulkan synchronization validation passed', flush=True)


def measure(folder, arm, kind, manifest):
    is_audit = kind == 'audit'
    bank = HERE/'banks'/arm
    args = ['rtk','proxy','python3',str(PROBE/'measure.py'),'--dest',str(folder),
            '--idle-seconds','7','--after-seconds','2']
    paths = [EXE, MASK, *(bank/name for name in manifest)]
    for path in paths:
        args.extend(('--hash',str(path)))
    control = ['sh','-c','log=$1; shift; exec "$@" 2>"$log"','sh',str(folder/'stderr.log')]
    subprocess.run([*args,'--',*control,*command(arm,660,is_audit)],cwd=ROOT,check=True)
    recorded = json.loads((folder/'run.json').read_text())
    expected = {str(EXE):sha(EXE),str(MASK):MASK_SHA} | {str(bank/name):digest for name,digest in manifest.items()}
    if recorded['input_sha256'] != expected or recorded['exit_code'] != 0:
        raise ValueError(f'Run input hashes or exit status do not qualify {folder}')
    stderr = (folder/'stderr.log').read_text()
    verify_selected(stderr, arm)
    timing = solver_stats(folder, True)
    result = {'kind':kind,'arm':arm,'timing':timing,'telemetry':qualify(folder),
              'fields':fields(stderr,CHECKPOINTS) if is_audit else {},'input_sha256':recorded['input_sha256']}
    (folder/'qualification.json').write_text(json.dumps(result,indent=2)+'\n')
    print(f'{folder.name} · {timing["cohort"]["gpu_ms"]["mean"]:.3f} ms solve · '
          f'{timing["cohort"]["transport_predict_ms"]["mean"]:.3f} ms prediction · '
          f'{result["telemetry"]["status"]}', flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('series')
    parser.add_argument('kind',choices=('timing','audit','validation'))
    parser.add_argument('arms',choices=ARMS,nargs='+')
    parser.add_argument('--validation-ticks',type=int,default=24,choices=range(1,661),metavar='1–660')
    args = parser.parse_args()
    if Path(args.series).name != args.series or args.series == '..':
        parser.error('Expected a single path component for the series name')
    manifests = verify_banks()
    if sha(MASK) != MASK_SHA:
        raise ValueError('Fitted Rolling Fire mask changed')
    target = HERE/'runs'/args.series
    target.mkdir(parents=True,exist_ok=False)
    for index,arm in enumerate(args.arms,1):
        wait_for_idle_gpu()
        folder = target/f'{index:02d}-{arm}'
        if args.kind == 'validation':
            validate(folder, arm, args.validation_ticks)
        else:
            measure(folder, arm, args.kind, manifests[arm])


if __name__ == '__main__':
    main()
