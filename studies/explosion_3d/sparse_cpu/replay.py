"""Compare the exact CPU experiments on the same evolving Vulkan replay."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import statistics
import subprocess

HERE = Path(__file__).resolve().parent
SITE = HERE.parents[2] / "outputs/site"
CASE_ROOT = SITE / "explosion-world-material/native/cases"
SHADERS = SITE / "explosion-sparse-first-pass/gpu/build"
RUNS = HERE / "runs"
AUTHORED = "authored-outside"
ENV = os.environ | {
    "VK_ICD_FILENAMES": "/usr/share/vulkan/icd.d/nvidia_icd.json",
    "VK_LAYER_VALIDATE_SYNC": "1",
}
MODES = {
    "control": ("tree-runner", False),
    "topology": ("sorted-runner", False),
    "spans": ("tree-runner", True),
    "combined": ("sorted-runner", True),
}
VOLATILE = {"gpu_ms", "cpu_plan_us", "advance_wall_ms", "commit_ms", "directory_maintenance",
            "cpu_plan_phases_us", "commit_parts_ms"}
TIMING_FIELDS = (
    "activation", "topology", "plan", "commit", "gather", "publish",
    "host_total", "directory", "gpu", "solver_step",
)


def read(path):
    return json.loads(path.read_text())


def write(path, value):
    path.write_text(json.dumps(value, indent=2) + "\n")


def run(case, scenario, variant, capture, validation, audit):
    runner, spans = MODES[variant]
    destination = RUNS / scenario / variant
    destination.mkdir(parents=True, exist_ok=True)
    config = read(CASE_ROOT / f"{case}.json")
    if not capture:
        config["snapshots"] = []
    elif case == AUTHORED:
        config["snapshots"] = [5, 30, 68]
    config.update(directory="paged" if case == "distance-far" else "window",
                  linearSlots=case == AUTHORED, validation=validation,
                  mergedSpans=spans, auditMetadata=audit)
    manifest = destination / "manifest.json"
    write(manifest, config)
    log_path = destination / "native.log"
    print(f"{scenario} / {variant}", flush=True)
    with log_path.open("w") as log:
        result = subprocess.run(
            ["rtk", "proxy", str(HERE / "build" / runner), str(manifest), str(destination), str(SHADERS)],
            env=ENV, stdout=log, stderr=subprocess.STDOUT,
        )
    log = log_path.read_text()
    if result.returncode or any(m in log for m in ("vulkan validation error", "SYNC-HAZARD", "Validation Error")):
        raise RuntimeError(f"{scenario}/{variant} failed\n{log[-2500:]}")
    receipt = read(destination / "receipt.json")
    assert "RTX 5070 Ti" in receipt["device"]
    assert receipt["steps"][-1]["step"] == config["steps"]
    return receipt


def checksums(destination):
    files = {}
    for path in sorted(destination.glob("step-*.bin")):
        with path.open("rb") as stream:
            files[path.name] = hashlib.file_digest(stream, "sha256").hexdigest()
    return files


def compare(control, candidate, tag):
    assert control["device"] == candidate["device"]
    assert control["fine_slots"] == candidate["fine_slots"] and control["air_slots"] == candidate["air_slots"]
    assert control["rejections"] == candidate["rejections"], tag
    for before, after in zip(control["steps"], candidate["steps"], strict=True):
        a = {key: val for key, val in before.items() if key not in VOLATILE}
        b = {key: val for key, val in after.items() if key not in VOLATILE}
        if a != b:
            keys = sorted(key for key in a.keys() | b.keys() if a.get(key) != b.get(key))
            raise AssertionError(f"{tag} at step {before['step']}: {keys}")


def checked_replay(case, scenario, variants, validation):
    receipts = {mode: run(case, scenario, mode, True, validation, True) for mode in variants}
    expected = receipts["control"]
    control_files = checksums(RUNS / scenario / "control")
    assert control_files
    for mode in variants:
        compare(expected, receipts[mode], scenario + "/" + mode)
        assert checksums(RUNS / scenario / mode) == control_files, f"{scenario}/{mode} fields differ"
        assert all("metadata_audit" in row for row in receipts[mode]["steps"])
    return {"variants": list(variants), "steps_per_variant": len(expected["steps"]),
            "checkpoint_files": sorted(control_files), "checkpoint_sha256": control_files,
            "rejections": expected["rejections"], "sync_validation": validation}


def timing_values(row):
    phases = row["cpu_plan_phases_us"]
    plan = row["cpu_plan_us"] / 1000
    commit = row["commit_ms"]
    directory = row["directory_maintenance"]
    return {
        "activation": phases["activation"] / 1000, "topology": phases["topology"] / 1000,
        "plan": plan, "commit": commit,
        "gather": row["commit_parts_ms"]["gather"], "publish": row["commit_parts_ms"]["publish"],
        "host_total": plan + commit, "directory": directory["build_ms"] + directory["host_upload_ms"],
        "gpu": sum(row["gpu_ms"].values()), "solver_step": plan + row["advance_wall_ms"] + commit,
    }


def timings(receipt):
    steps = [timing_values(row) for row in receipt["steps"]]
    def summary(key):
        points = [row[key] for row in steps]
        return {"p50": statistics.median(points),
                "p95": statistics.quantiles(points, n=20, method="inclusive")[18],
                "early": points[4], "mid": points[29], "late": points[67]}
    return {key: summary(key) for key in TIMING_FIELDS}


def run_timing(batches, variants):
    results = {mode: [] for mode in variants}
    cases = list(variants)
    for number in range(1, batches+1):
        scenario = f"timed-{number}"
        order = cases if number % 2 else cases[::-1]
        receipts = {mode: run(AUTHORED, scenario, mode, False, False, False) for mode in order}
        for mode in variants:
            compare(receipts["control"], receipts[mode], scenario + "/" + mode)
            results[mode].append(timings(receipts[mode]))
    combined = {}
    for mode, summaries in results.items():
        combined[mode] = {
            phase: {
                stat: statistics.median(summary[phase][stat] for summary in summaries)
                for stat in ("p50", "p95", "early", "mid", "late")
            }
            for phase in TIMING_FIELDS
        }
    write(RUNS / "timing.json", {"batches": batches, "metrics": combined, "per_run": results,
                                 "device": receipts["control"]["device"]})


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("action", choices=("preflight", "audit", "time"))
    parser.add_argument("--batches", type=int, default=3)
    parser.add_argument("--run-set", type=str)
    args = parser.parse_args()
    if args.run_set:
        if not args.run_set.isidentifier():
            parser.error("--run-set must be an identifier")
        RUNS = RUNS / args.run_set
    RUNS.mkdir(parents=True, exist_ok=True)
    if args.action == "preflight":
        data = {
            case: checked_replay(case, f"preflight-{case}", ("control", "topology"), True)
            for case in ("distance-far", "stress-retry")
        }
        write(RUNS / "preflight.json", data)
    elif args.action == "audit":
        audit = {"authored": checked_replay(AUTHORED, "authored-audit", MODES, False)}
        for case in ("distance-far", "stress-retry"):
            audit[case] = checked_replay(case, f"{case}-audit", ("control", "combined"), True)
        write(RUNS / "audit.json", audit)
    else:
        if args.batches < 1:
            raise ValueError("at least one batch is required")
        run_timing(args.batches, MODES)
