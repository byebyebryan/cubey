#!/usr/bin/env python3
"""Apply the reviewed predictor delta to a fresh local experiment directory."""

import argparse
from hashlib import sha256
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory

STUDY = Path(__file__).resolve().parent


def prepare(worktree: Path, name: str) -> Path:
    outputs = worktree / 'outputs'
    target = outputs / name
    if Path(name).name != name or name == '..' or target.exists() or target.is_symlink():
        raise ValueError('Choose an unused directory name under the experimental worktree outputs')

    control = outputs / 'pyro-airflow-filter-ab'
    solver = control / 'host/sparse_pyro_solver.cpp'
    driver = outputs / 'pyro-corrector-profile/host/rolling_driver.cpp'
    shaders = control / 'shaders/source/manual/generic'
    preimages = {
        solver:'6cd1d766b10a3620225bff0cf0ccaf0ce590cb2b981383b2588d743b160f759a',
        driver:'c1d58920bba475b8fbc2893fc60299d6335e2cd6276c221935af197d22c61d97',
        shaders/'sparse_transport_body.glsl':'95d8f0e8bfcf76a8a7465ca1a261e9cc587832fa0f2a78408f7dc42d4004694c',
    }
    for source, expected in preimages.items():
        if sha256(source.read_bytes()).hexdigest() != expected:
            raise ValueError(f'Unexpected reference source: {source}')
    with TemporaryDirectory(prefix='.prepare-predictor-', dir=outputs) as directory:
        staging = Path(directory) / name
        (staging/'host').mkdir(parents=True)
        shutil.copyfile(solver, staging/'host/sparse_pyro_solver.cpp')
        shutil.copyfile(driver, staging/'host/rolling_driver.cpp')
        shutil.copytree(shaders, staging/'shader')
        subprocess.run(['rtk', 'proxy', 'patch', '--batch', '--forward', '--fuzz=0', '-p1',
                        '-i', str(STUDY/'predictor.patch')], cwd=staging, check=True)
        for path in ('build_replay.py', 'run.py', 'summarize.py'):
            shutil.copyfile(STUDY/path, staging/path)
        staging.rename(target)
    return target


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--worktree', type=Path, required=True,
                        help='Retained experimental Cubey worktree with build and reference outputs')
    parser.add_argument('--name', default='pyro-dedicated-predictor-rerun')
    args = parser.parse_args()
    print(prepare(args.worktree.resolve(), args.name))


if __name__ == '__main__':
    main()
