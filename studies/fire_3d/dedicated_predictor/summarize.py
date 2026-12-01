"""Verify paired evidence and emit the browser report's input data."""

import csv
import json
from statistics import fmean

from run import ARMS, CHECKPOINTS, HERE
from profile import COHORT, SEGMENTS

OLD_DENSE = HERE.with_name('pyro-dense-sparse-stages') / 'report/results.json'
FIELD_REFERENCE = HERE.with_name('gpu-activation-bench') / 'report/results.json'
FIELDS = {'whole':('cohort','gpu_ms'), 'early':('Early','gpu_ms'),
          'late':('Late','gpu_ms'), 'predict':('cohort','transport_predict_ms')}


def get_metric(trial, name):
    window, field = FIELDS[name]
    summary = trial['timing']
    return (summary['cohort'] if window == 'cohort' else summary['segments'][window])[field]


def read_cases():
    return {path.parent:json.loads(path.read_text())
            for path in sorted((HERE/'runs').glob('*/*/qualification.json'))}


def read_pairs(cases):
    trials = []
    for folder, trial in cases.items():
        if trial['kind'] == 'timing':
            ident = str(folder.relative_to(HERE/'runs'))
            qualified = trial['telemetry']['accepted_telemetry']
            trials.append({'id':ident, 'arm':trial['arm'], 'order':len(trials)+1,
                           'accepted':qualified, 'status':trial['telemetry']['status'],
                           **{name:get_metric(trial,name)['mean'] for name in ('whole','predict','early')}})

    pairs = []
    for index in range(0, len(trials), 2):
        pair = trials[index:index+2]
        if len(pair) != 2 or not all(trial['accepted'] for trial in pair):
            continue
        if {trial['arm'] for trial in pair} != set(ARMS):
            raise ValueError(f'Expected a matched pair at positions {index+1} and {index+2}')
        by_arm = {trial['arm']:trial for trial in pair}
        pairs.append({'ids':[trial['id'] for trial in pair], 'order':[trial['arm'] for trial in pair],
                      **{f'{name}_gain_ms':by_arm['generic'][name]-by_arm['dedicated'][name]
                         for name in ('whole','predict','early')}})
    if {tuple(pair['order']) for pair in pairs} != {ARMS, ARMS[::-1]}:
        raise ValueError('Need a qualified pair in each launch order')
    ids = {ident for pair in pairs for ident in pair['ids']}
    for trial in trials:
        if trial['accepted'] and trial['id'] not in ids:
            trial['status'] += ' · companion unqualified'
            trial['accepted'] = False
    return trials, pairs


def fields_and_validation(cases):
    early = {trial['arm']:trial for trial in cases.values()
             if trial['kind']=='validation' and trial['ticks']==24}
    full = {trial['arm']:trial for trial in cases.values()
            if trial['kind']=='validation' and trial['ticks']==660}
    if set(early) != set(ARMS) or set(full) != set(ARMS):
        raise ValueError('Missing full or short synchronization validation result')
    generic = full['generic']['fields']
    candidate = full['dedicated']['fields']
    expected = json.loads(FIELD_REFERENCE.read_text())['expected_checkpoint_digests']
    if generic != expected:
        raise ValueError('Generic arm disagrees with the retained Rolling Fire raw checkpoint digests')
    by_tick = []
    for tick in (24, *CHECKPOINTS):
        if tick == 24:
            reference, result = [early[arm]['fields']['24'] for arm in ARMS]
        else:
            reference,result = generic[str(tick)],candidate[str(tick)]
        by_tick.append({'tick':tick,'keys_match':reference[:4]==result[:4],
                        'airflow_match':reference[4]==result[4], 'material_match':reference[5]==result[5],
                        'generic_digests':reference, 'dedicated_digests':result})
    parity = {'exact':all(row['keys_match'] and row['airflow_match'] and row['material_match'] for row in by_tick),
              'checkpoints':by_tick,
              'note':'Raw digests cover world keys, complete airflow payloads and complete material payloads. '
                     'The generic arm also matches the retained four reference checkpoint digests.'}
    validation = {'passed':all(trial['passed'] for trial in (*early.values(),*full.values())),
                  'note':'Both arms completed the full 660-tick Rolling Fire replay with Vulkan synchronization '
                         'validation enabled. The 24-tick smoke checks used the same validation setup.'}
    return parity, validation


def summarize(cases, trials):
    means = {}
    for arm in ARMS:
        paths = [HERE/'runs'/trial['id'] for trial in trials if trial['arm']==arm and trial['accepted']]
        means[arm] = {name:{stat:fmean(get_metric(cases[path],name)[stat] for path in paths)
                            for stat in ('mean','p95')} for name in FIELDS}
    generic, dedicated = [means[arm] for arm in ARMS]
    gain = generic['whole']['mean']-dedicated['whole']['mean']
    return means, gain, (generic['predict']['mean']-dedicated['predict']['mean'])


def publish_inputs():
    cases = read_cases()
    trials, pairs = read_pairs(cases)
    parity, validation = fields_and_validation(cases)
    arms, solve_gain, predictor_gain = summarize(cases, trials)
    clear_gain = all(pair['whole_gain_ms']>0 and pair['predict_gain_ms']>0 for pair in pairs)
    if validation['passed'] and parity['exact'] and clear_gain:
        verdict = 'Carry forward the dedicated manual predictor'
    elif not (validation['passed'] and parity['exact']):
        verdict = 'Keep the generic predictor pending numerical qualification'
    else:
        verdict = 'Keep the generic predictor for this workload'
    generic, dedicated = (arms[arm] for arm in ARMS)
    difference = (f'Whole-solve GPU mean went from {generic["whole"]["mean"]:.2f} to '
                  f'{dedicated["whole"]["mean"]:.2f} ms ({-solve_gain/generic["whole"]["mean"]:+.1%}). '
                  f'Fine prediction went from {generic["predict"]["mean"]:.2f} to '
                  f'{dedicated["predict"]["mean"]:.2f} ms.')
    dense = json.loads(OLD_DENSE.read_text())['profiles']['dense-full']['mean']
    result = {'gpu':'NVIDIA GeForce RTX 5070 Ti', 'verdict':verdict, 'summary':difference,
              'baseline_context':f'The earlier matched dense comparison averaged {dense:.2f} ms for a fully '
                                 'instrumented dense GPU solve. It is context from a separate run.',
              'method':'Each run advances the same 660 ticks on the existing fitted mask stream and Rolling Fire '
                       'sources. Each tick dispatches fine prediction once and passes that output into correction. '
                       'Both arms keep the same generic bridge, dedicated corrector, and seam-optimized Jacobi. '
                       'Four checkpoints interrupt only the validation runs. Timing runs are counterbalanced, '
                       'screened by host and GPU telemetry, and aggregated over the same retained ticks. '
                       'The table averages the mean and p95 of each qualified run.',
              'scope':'GPU solver time for headless Rolling Fire with contiguous Replay2 storage and fixed '
                      'activity masks. Rendering, adaptive activation, packed storage, and Explosion performance '
                      'are outside this comparison. The implementation and binaries are experimental outputs.',
              'arms':arms,'trials':trials,'pairs':pairs,'parity':parity,'validation':validation,
              'gain_ms':{'whole':solve_gain,'predict':predictor_gain},
              'scored_ticks':len(COHORT),'early_ticks':len(SEGMENTS['Early'])}
    (HERE/'results.json').write_text(json.dumps(result,indent=2)+'\n')
    selected = set(COHORT)
    with (HERE/'ticks.csv').open('w',newline='') as out:
        columns = ('run','arm','tick','scored','gpu_ms','transport_predict_ms','transport_correct_ms',
                   'transport_bridge_ms','jacobi_ms','projection_confinement_ms')
        writer = csv.DictWriter(out,columns)
        writer.writeheader()
        for trial in trials:
            if not trial['accepted']:
                continue
            with (HERE/'runs'/trial['id']/'run.log').open(newline='') as raw:
                for row in csv.DictReader(raw):
                    writer.writerow({key:row[key] for key in columns[2:] if key != 'scored'} |
                                    {'run':trial['id'],'arm':trial['arm'],'scored':int(int(row['tick']) in selected)})
    print(json.dumps({key:result[key] for key in ('verdict','arms','pairs','parity','validation')},indent=2))


if __name__ == '__main__':
    publish_inputs()
