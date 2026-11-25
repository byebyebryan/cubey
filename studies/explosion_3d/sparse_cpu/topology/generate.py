"""Keep the archived topology ABI, validation helpers, and shuffle as the control."""
from pathlib import Path

HERE = Path(__file__).resolve().parent
ARCHIVE = HERE.parent / "reference/topology.h"
GENERATED = HERE / "generated"


def replace(source, before, after):
    assert source.count(before) == 1, before
    return source.replace(before, after)


def generate():
    source = ARCHIVE.read_text()
    source = source[source.index("class Topology {"):]
    source = source.removesuffix("}  // namespace world_air\n")
    assert source.count("std::map<Key, std::int32_t> active_by_key_;") == 2
    source = replace(source, "    std::map<Key, std::int32_t> active_by_key_;\n", "")
    source = replace(source, "  std::map<Key, std::int32_t> active_by_key_;",
                     "  std::shared_ptr<const std::vector<MapRecord>> committed_;")
    source = replace(source, "      active_by_key_ = std::move(other.active_by_key_);\n", "")
    source = replace(source, "    std::vector<MapRecord> sorted_map_;",
                     "    std::shared_ptr<std::vector<MapRecord>> sorted_map_;")
    source = replace(source, "      return sorted_map_;",
                     "      return sorted_map_ ? std::span<const MapRecord>(*sorted_map_) : std::span<const MapRecord>{};")
    source = replace(source, "      return work_records_;",
                     "      return work_records_.empty() ? sorted_map() : std::span<const MapRecord>(work_records_);")
    first = source.index("  [[nodiscard]] PrepareResult prepare(")
    last = source.index("  // Commit after", first)
    source = source[:first] + (HERE / "prepare.inc").read_text() + "\n" + source[last:]
    first = source.index("  [[nodiscard]] static std::int32_t neighbor_slot(")
    last = source.index("  static void shuffle(", first)
    source = source[:first] + source[last:]
    source = replace(source, "    active_by_key_ = std::move(transaction.active_by_key_);",
                     "    committed_ = transaction.sorted_map_;")
    source = replace(source, "    return active_by_key_.size();", "    return committed_records().size();")
    source = replace(source, " private:\n  [[nodiscard]] static std::size_t checked_capacity", """ private:
  [[nodiscard]] std::span<const MapRecord> committed_records() const noexcept {
    return committed_ ? std::span<const MapRecord>(*committed_) : std::span<const MapRecord>{};
  }

  [[nodiscard]] static std::size_t checked_capacity""")
    preamble = """#pragma once

#include "../../reference/topology.h"

#include <memory>

namespace cpu_topology {
using world_air::Error;
using world_air::Key;
using world_air::MapRecord;
using world_air::NeighborRow;
using world_air::PoolDimensions;
using world_air::SlotOrder;

"""
    GENERATED.mkdir(exist_ok=True)
    header = GENERATED / "topology.h"
    header.write_text(preamble + (HERE / "face_rows.inc").read_text() + "\n" + source
                      + "}  // namespace cpu_topology\n")
    return header


if __name__ == "__main__":
    generate()
