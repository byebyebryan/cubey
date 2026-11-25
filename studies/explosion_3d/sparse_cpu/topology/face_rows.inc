[[nodiscard]] constexpr Key key_of(const MapRecord& record) noexcept {
  return {record.x, record.y, record.z};
}

// The input is the sorted active map with checked face coordinates. For each
// axis the shifted keys have the same ordering, so one merge finds both
// directions of every valid face, including across signed world coordinates.
[[nodiscard]] inline std::vector<NeighborRow> build_face_rows(
    std::span<const MapRecord> records, std::size_t capacity) {
  struct Axis {
    std::int32_t Key::*coordinate;
    std::int32_t NeighborRow::*positive;
    std::int32_t NeighborRow::*negative;
  };
  constexpr std::array axes{
      Axis{&Key::x, &NeighborRow::px, &NeighborRow::nx},
      Axis{&Key::y, &NeighborRow::py, &NeighborRow::ny},
      Axis{&Key::z, &NeighborRow::pz, &NeighborRow::nz},
  };
  std::vector<NeighborRow> rows(capacity);
  for (const auto& axis : axes) {
    std::size_t right = 0;
    for (const auto& left : records) {
      auto shifted = key_of(left);
      ++(shifted.*axis.coordinate);
      while (right < records.size() && key_of(records[right]) < shifted) ++right;
      if (right == records.size()) break;
      if (key_of(records[right]) == shifted) {
        const auto neighbor = records[right].slot;
        rows[left.slot].*axis.positive = neighbor;
        rows[neighbor].*axis.negative = left.slot;
      }
    }
  }
  return rows;
}
