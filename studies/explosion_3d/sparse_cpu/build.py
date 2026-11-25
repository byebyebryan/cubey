"""Build paired replay runners against the existing Vulkan shaders."""
import argparse
import importlib.util
from pathlib import Path
import subprocess

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
FIRST = REPO / "outputs/site/explosion-sparse-first-pass"
BUILD = HERE / "build"


def replace(source, before, after):
    if source.count(before) != 1:
        raise ValueError(f"expected one replay hook {before!r}")
    return source.replace(before, after)


def generated_topology():
    module_path = HERE / "topology/generate.py"
    spec = importlib.util.spec_from_file_location("cpu_pass_topology", module_path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module.generate()


def write_gpu_headers(topology_header):
    directory = (FIRST / "gpu/directory.h").read_text()
    directory = replace(directory, '#include "../../explosion-world-material/activation/activation.h"',
                        '#include "../reference/activation.h"')
    directory = replace(directory, """inline FaceLocality face_locality(const world_air::Topology::Transaction& topology,
                                  const I3& extent) {""", """inline FaceLocality face_locality(std::span<const MapRecord> work,
                                  std::span<const world_air::NeighborRow> rows, const I3& extent) {""")
    directory = replace(directory, "    for (const auto& record : topology.work_records()) {",
                        "    for (const auto& record : work) {")
    directory = replace(directory, "        const auto& neighbors = topology.neighbors_by_slot()[record.slot];",
                        "        const auto& neighbors = rows[record.slot];")
    (BUILD / "directory.h").write_text(directory)

    gpu = (FIRST / "gpu/build/gpu.h").read_text()
    gpu = replace(gpu, '#include "../directory.h"',
                  f'#include "directory.h"\n#include "{topology_header}"')
    gpu = replace(gpu, "using Tx = world_air::Topology::Transaction;", """#if USE_SORTED_TOPOLOGY
using SolverTopology = cpu_topology::Topology;
#else
using SolverTopology = world_air::Topology;
#endif
using Tx = SolverTopology::Transaction;""")
    gpu = replace(gpu, "    const auto measured = slot_directory::face_locality(topology, extent);", """    auto rows = topology.neighbors_by_slot();
    const auto diagnostic_rows = rows.empty()
        ? cpu_topology::build_face_rows(topology.sorted_map(), topology.slot_owners().size())
        : std::vector<world_air::NeighborRow>{};
    if (rows.empty()) rows = diagnostic_rows;
    const auto measured = slot_directory::face_locality(topology.work_records(), rows, extent);""")
    (BUILD / "gpu.h").write_text(gpu)


def write_runner(with_spans):
    source = (FIRST / "gpu/build/material-optimized.cpp").read_text()
    source = replace(source, '#include "outputs/site/explosion-sparse-first-pass/cpu/activation_sparse_adapter.h"',
                     '#include "../reference/activation_sparse_adapter.h"')
    includes = '#include "gpu.h"\n#include <openssl/sha.h>'
    if with_spans:
        includes += f'\n#include "{HERE / "wake/activation_spans.h"}"'
    source = replace(source, '#include "gpu.h"', includes)
    source = replace(source, "using Plans = world_air::Topology;", "using Plans = SolverTopology;")
    source = replace(source, "    bool dense;\n    std::size_t bins_capacity;",
                     "    bool dense;\n    bool merged_spans;\n    std::size_t bins_capacity;")
    source = replace(source, '      : dense(config.value("dense",false)), bins_capacity',
                     '      : dense(config.value("dense",false)), merged_spans(config.value("mergedSpans",false)), bins_capacity')
    source = replace(
        source,
        """    result.plan = explosion_world_material::build_activation_sparse(ctx.configuration,ctx.previous_fine,
                                               ctx.previous_air,ctx.quiet,sources);""",
        ("""    auto build = ctx.merged_spans ? explosion_world_material::build_activation_spans
                                  : explosion_world_material::build_activation_sparse;"""
         if with_spans else """    if (ctx.merged_spans) throw std::logic_error("wake spans were excluded from build");
    auto build = explosion_world_material::build_activation_sparse;""")
        + """
    result.plan = build(ctx.configuration,ctx.previous_fine,ctx.previous_air,ctx.quiet,sources);""",
    )
    source = replace(source, "    result.fine=ctx.fine.prepare(ask_fine);", """#if USE_SORTED_TOPOLOGY
    result.fine=ctx.fine.prepare(ask_fine,false);
#else
    result.fine=ctx.fine.prepare(ask_fine);
#endif""")
    source = replace(source, "void commit(PlanContext& ctx, Gpu& gpu, Admission& next) {",
                     (HERE / "audit.inc").read_text() + """
struct CommitTimes { double gather_ms; double publish_ms; };

CommitTimes commit(PlanContext& ctx, Gpu& gpu, Admission& next) {
    using Ms = std::chrono::duration<double,std::milli>;
    const auto gather_start=Clock::now();""")
    source = replace(source, "    ctx.quiet=std::move(next.plan.proposed_quiet_ages);", """    const auto publish_start=Clock::now();
    ctx.quiet=std::move(next.plan.proposed_quiet_ages);""")
    source = replace(source, "throw std::logic_error(\"topology commit rejected after successful fence\");\n    }",
                     """throw std::logic_error("topology commit rejected after successful fence");
    }
    return {Ms(publish_start-gather_start).count(), Ms(Clock::now()-publish_start).count()};""")
    source = replace(source, '    const auto captures=config.value("snapshots",std::set<U32>{});',
                     '    const auto captures=config.value("snapshots",std::set<U32>{});\n'
                     '    const bool audit=config.value("auditMetadata",false);')
    source = replace(source, '        const auto commit_start=Clock::now();\n        commit(ctx,gpu,next);',
                     '''        if (audit) row["metadata_audit"]=admission_audit(next);
        const auto commit_start=Clock::now();
        const auto commit_parts=commit(ctx,gpu,next);
        row["commit_parts_ms"]={{"gather",commit_parts.gather_ms},{"publish",commit_parts.publish_ms}};''')
    (BUILD / "runner.cpp").write_text(source)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--without-spans", action="store_true")
    args = parser.parse_args()
    BUILD.mkdir(exist_ok=True)
    write_gpu_headers(generated_topology())
    write_runner(not args.without_spans)
    for candidate, binary in ((0, "tree-runner"), (1, "sorted-runner")):
        command = ["rtk", "proxy", "clang++", "-std=c++20", "-O2", "-Wall", "-Wextra", "-Wpedantic",
                   "-Wno-missing-field-initializers", "-I.", "-Iinclude",
                   "-Ibuild/dev/_deps/nlohmann_json-src/include", f"-DUSE_SORTED_TOPOLOGY={candidate}",
                   str(BUILD / "runner.cpp"), "projects/fluid/sim/pyro_3d/pyro_3d_sources.cpp",
                   "-o", str(BUILD / binary), "build/dev/src/cubey/libcubey_vulkan.a",
                   "build/dev/src/cubey/libcubey_core.a", "/usr/lib/libvulkan.so", "-lcrypto", "-pthread"]
        subprocess.run(command, cwd=REPO, check=True)


if __name__ == "__main__":
    main()
