"""Build the isolated live-prediction runner and verify its two shader banks."""

from hashlib import file_digest
import json
from pathlib import Path
import shutil
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
CONTROL = ROOT / 'outputs/pyro-airflow-filter-ab/shaders/banks/manual'
PREDICTOR = 'sparse_transport_gpu_planned_predictor.comp.spv'
PREDICTOR_SHA = '01dbf1d27d2103e38bd4d9b100eebc2ed88e6fd385a614d2e915e3f226e3b771'
GENERIC = 'sparse_transport_gpu_planned.comp.spv'
CORRECTOR = 'sparse_transport_gpu_planned_corrector.comp.spv'
JACOBI = 'sparse_flow_gpu_planned_jacobi.comp.spv'
MASK_SHA = '1b564be03e6379ac46ff1a599268ccfb708d7081bda3649fd8aa30fe267287ea'
HOST_BASE = ROOT / 'outputs/pyro-airflow-filter-ab/host'
EXE = HERE / 'host/rolling_replay'
sys.path.insert(0, str(HOST_BASE))
import build as retained


def sha(path):
    with path.open('rb') as stream:
        return file_digest(stream, 'sha256').hexdigest()


def bank_files(path):
    return {p.relative_to(path).as_posix(): sha(p) for p in path.rglob('*.spv')}


def verify_banks():
    baseline = bank_files(HERE/'banks/generic')
    candidate = bank_files(HERE/'banks/dedicated')
    if (baseline != bank_files(CONTROL) or candidate.keys() != baseline.keys() | {PREDICTOR}
            or any(candidate[name] != value for name,value in baseline.items())
            or candidate[PREDICTOR] != PREDICTOR_SHA):
        raise ValueError('Shader bank differences must consist of the single known predictor module')
    return {'generic':baseline, 'dedicated':candidate}


def shaders():
    generic_source = ROOT/'outputs/pyro-airflow-filter-ab/shaders/source/manual/generic'
    dedicated_source = HERE/'shader'
    stage = 'int stage = pc.box_max_stage.w;'
    for source in generic_source.iterdir():
        target = dedicated_source/source.name
        if source.name == 'sparse_transport_body.glsl':
            original = source.read_text()
            if original.count(stage) != 1 or original.replace(stage, 'const int stage = 0;') != target.read_text():
                raise ValueError('The prior predictor shader source exceeded the stage-selector change')
        elif source.read_bytes() != target.read_bytes():
            raise ValueError(f'The prior predictor changed include {source.name}')
    fresh = HERE/'banks'
    fresh.mkdir(exist_ok=False)
    for arm in ('generic','dedicated'):
        shutil.copytree(CONTROL, fresh/arm, ignore=shutil.ignore_patterns('*.d'))
    predictor = fresh/'dedicated'/PREDICTOR
    includes = (ROOT/'projects/fluid/sim/common/shaders', ROOT/'shaders',
                ROOT.parent/'cubey-pyro-sparse/build/release/_deps/fastnoise_lite-src/GLSL')
    retained.run(['glslangValidator', *[f'-I{path}' for path in includes], '-V',
                  str(dedicated_source/GENERIC.removesuffix('.spv')), '-o', str(predictor)], cwd=ROOT)
    retained.run(['spirv-val', '--target-env', 'vulkan1.0', str(predictor)], cwd=ROOT)
    text = retained.run(['spirv-dis', str(predictor)], cwd=ROOT, capture=True).stdout
    if 'OpImageSample' in text or 'OpImageRead' not in text:
        raise ValueError('Expected the manual storage-image sampler')
    manifests = verify_banks()
    (HERE/'shaders.json').write_text(json.dumps(manifests, indent=2)+'\n')


def host():
    entries = json.loads(retained.COMPILE_DATABASE.read_text())
    objects = []
    for source_name, reference_name, include_sparse, include_root in (
            ('sparse_pyro_solver.cpp', 'sparse_pyro_solver.cpp', True, False),
            ('rolling_driver.cpp', 'sparse_pyro_verify_rolling.cpp', False, True)):
        source = HERE/'host'/source_name
        target = source.with_suffix('.o')
        retained.compile_object(retained.find_compile_entry(entries, reference_name, '/fire_3d/'),
                                source, target, add_sparse_include=include_sparse,
                                add_root_include=include_root)
        objects.append(target)
    objects.extend((HOST_BASE/'gpu_timestamps.cpp.o', HOST_BASE/'pyro_3d_sources_rolling.cpp.o'))
    retained.link_executable('cubey_project_fire_3d', 'fire_3d', EXE, objects)


if __name__ == '__main__':
    shaders()
    host()
