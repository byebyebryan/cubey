#pragma once

#include <algorithm>
#include <array>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <optional>
#include <span>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

namespace world_air {

struct Key {
  std::int32_t x{};
  std::int32_t y{};
  std::int32_t z{};

  friend constexpr bool operator==(const Key&, const Key&) = default;
  friend constexpr auto operator<=>(const Key&, const Key&) = default;
};

struct FloorSplit {
  std::int32_t tile{};
  std::int32_t local{};
};

// Split a signed cell index using mathematical floor division. The local part
// is always in [0, cells_per_tile), including for negative cell indices.
[[nodiscard]] inline std::optional<FloorSplit> split_cell(
    std::int32_t cell, std::int32_t cells_per_tile) noexcept {
  if (cells_per_tile <= 0) return std::nullopt;
  const std::int64_t divisor = cells_per_tile;
  std::int64_t tile = static_cast<std::int64_t>(cell) / divisor;
  std::int64_t local = static_cast<std::int64_t>(cell) % divisor;
  if (local < 0) {
    --tile;
    local += divisor;
  }
  return FloorSplit{static_cast<std::int32_t>(tile),
                    static_cast<std::int32_t>(local)};
}

[[nodiscard]] inline std::optional<std::int32_t> floor_div(
    std::int32_t value, std::int32_t divisor) noexcept {
  const auto split = split_cell(value, divisor);
  if (!split) return std::nullopt;
  return split->tile;
}

[[nodiscard]] inline std::optional<std::int32_t> local_remainder(
    std::int32_t value, std::int32_t divisor) noexcept {
  const auto split = split_cell(value, divisor);
  if (!split) return std::nullopt;
  return split->local;
}

struct PoolDimensions {
  std::uint32_t x{};
  std::uint32_t y{};
  std::uint32_t z{};
};

enum class SlotOrder { Linear, Shuffled, Direct };

enum class Error {
  None,
  InvalidPoolDimensions,
  SlotCountOverflow,
  DuplicateKey,
  KeyNeighborOverflow,
  KeyOutsideDirectBox,
  UnionCapacityExceeded,
  GenerationOverflow,
  VersionOverflow,
  StaleVersion,
  InvalidTransaction,
  ForeignTransaction,
};

[[nodiscard]] constexpr std::string_view error_name(Error error) noexcept {
  switch (error) {
    case Error::None: return "none";
    case Error::InvalidPoolDimensions: return "invalid pool dimensions";
    case Error::SlotCountOverflow: return "slot count overflow";
    case Error::DuplicateKey: return "duplicate key";
    case Error::KeyNeighborOverflow: return "signed neighbor key overflow";
    case Error::KeyOutsideDirectBox: return "key outside direct box";
    case Error::UnionCapacityExceeded: return "old/new union exceeds pool";
    case Error::GenerationOverflow: return "slot generation overflow";
    case Error::VersionOverflow: return "topology version overflow";
    case Error::StaleVersion: return "stale topology version";
    case Error::InvalidTransaction: return "invalid or moved-from transaction";
    case Error::ForeignTransaction: return "transaction belongs to another topology";
  }
  return "unknown topology error";
}

struct alignas(16) MapRecord {
  // Sorted-map and input-order work records both use this physical layout.
  std::int32_t x{};
  std::int32_t y{};
  std::int32_t z{};
  std::int32_t slot{};
};
static_assert(sizeof(MapRecord) == 16);
static_assert(alignof(MapRecord) == 16);
static_assert(offsetof(MapRecord, x) == 0);
static_assert(offsetof(MapRecord, y) == 4);
static_assert(offsetof(MapRecord, z) == 8);
static_assert(offsetof(MapRecord, slot) == 12);

struct alignas(16) NeighborRow {
  // First ivec4: +x, -x, +y, -y. Second ivec4: +z, -z, padding, padding.
  std::int32_t px{-1};
  std::int32_t nx{-1};
  std::int32_t py{-1};
  std::int32_t ny{-1};
  std::int32_t pz{-1};
  std::int32_t nz{-1};
  std::int32_t pad0{-1};
  std::int32_t pad1{-1};
};
static_assert(sizeof(NeighborRow) == 32);
static_assert(alignof(NeighborRow) == 16);
static_assert(offsetof(NeighborRow, pz) == 16);
static_assert(offsetof(NeighborRow, pad1) == 28);

class Topology {
 public:
  class Transaction {
   public:
    Transaction(const Transaction&) = delete;
    Transaction& operator=(const Transaction&) = delete;
    Transaction(Transaction&& other) noexcept { *this = std::move(other); }
    Transaction& operator=(Transaction&& other) noexcept {
      if (this == &other) return *this;
      owner_ = std::exchange(other.owner_, nullptr);
      base_version_ = std::exchange(other.base_version_, 0);
      old_count_ = std::exchange(other.old_count_, 0);
      current_count_ = std::exchange(other.current_count_, 0);
      union_count_ = std::exchange(other.union_count_, 0);
      high_water_ = std::exchange(other.high_water_, 0);
      sorted_map_ = std::move(other.sorted_map_);
      work_list_ = std::move(other.work_list_);
      work_records_ = std::move(other.work_records_);
      neighbors_by_slot_ = std::move(other.neighbors_by_slot_);
      entering_slots_ = std::move(other.entering_slots_);
      retiring_slots_ = std::move(other.retiring_slots_);
      slot_owners_ = std::move(other.slot_owners_);
      generations_ = std::move(other.generations_);
      active_by_key_ = std::move(other.active_by_key_);
      return *this;
    }

    [[nodiscard]] std::uint64_t base_version() const noexcept {
      return base_version_;
    }
    [[nodiscard]] std::size_t old_count() const noexcept { return old_count_; }
    [[nodiscard]] std::size_t current_count() const noexcept {
      return current_count_;
    }
    [[nodiscard]] std::size_t union_count() const noexcept { return union_count_; }
    [[nodiscard]] std::size_t high_water() const noexcept { return high_water_; }
    [[nodiscard]] std::span<const MapRecord> sorted_map() const noexcept {
      return sorted_map_;
    }
    [[nodiscard]] std::span<const std::int32_t> work_list() const noexcept {
      return work_list_;
    }
    [[nodiscard]] std::span<const MapRecord> work_records() const noexcept {
      return work_records_;
    }
    [[nodiscard]] std::span<const NeighborRow> neighbors_by_slot() const noexcept {
      return neighbors_by_slot_;
    }
    [[nodiscard]] std::span<const std::int32_t> entering_slots() const noexcept {
      return entering_slots_;
    }
    [[nodiscard]] std::span<const std::int32_t> retiring_slots() const noexcept {
      return retiring_slots_;
    }
    [[nodiscard]] std::span<const std::optional<Key>> slot_owners() const noexcept {
      return slot_owners_;
    }
    [[nodiscard]] std::span<const std::uint32_t> generations() const noexcept {
      return generations_;
    }

   private:
    friend class Topology;
    explicit Transaction(const Topology* owner) : owner_(owner) {}

    const Topology* owner_{};
    std::uint64_t base_version_{};
    std::size_t old_count_{};
    std::size_t current_count_{};
    std::size_t union_count_{};
    std::size_t high_water_{};
    std::vector<MapRecord> sorted_map_;
    std::vector<std::int32_t> work_list_;
    std::vector<MapRecord> work_records_;
    std::vector<NeighborRow> neighbors_by_slot_;
    std::vector<std::int32_t> entering_slots_;
    std::vector<std::int32_t> retiring_slots_;
    std::vector<std::optional<Key>> slot_owners_;
    std::vector<std::uint32_t> generations_;
    std::map<Key, std::int32_t> active_by_key_;
  };

  struct PrepareResult {
    std::optional<Transaction> transaction;
    Error error{Error::None};
    std::size_t old_count{};
    std::size_t requested_count{};
    std::size_t union_count{};
    std::size_t capacity{};

    [[nodiscard]] explicit operator bool() const noexcept {
      return error == Error::None && transaction.has_value();
    }
  };

  struct CommitResult {
    Error error{Error::None};
    std::uint64_t version{};

    [[nodiscard]] explicit operator bool() const noexcept {
      return error == Error::None;
    }
  };

  explicit Topology(PoolDimensions dimensions,
                    SlotOrder order = SlotOrder::Linear,
                    Key direct_origin = {},
                    std::uint64_t shuffle_seed = 0x574f524c44414952ULL)
      : dimensions_(dimensions),
        order_(order),
        direct_origin_(direct_origin),
        capacity_(checked_capacity(dimensions)),
        owners_(capacity_),
        generations_(capacity_, 0) {
    if (order_ != SlotOrder::Linear && order_ != SlotOrder::Shuffled &&
        order_ != SlotOrder::Direct) {
      throw std::invalid_argument("unknown world-air slot order");
    }
    if (order_ == SlotOrder::Direct && !direct_box_fits()) {
      throw std::invalid_argument("direct key box exceeds signed int32 keys");
    }
    if (order_ != SlotOrder::Direct) {
      allocation_order_.resize(capacity_);
      for (std::size_t slot = 0; slot < capacity_; ++slot) {
        allocation_order_[slot] = static_cast<std::int32_t>(slot);
      }
      if (order_ == SlotOrder::Shuffled) shuffle(allocation_order_, shuffle_seed);
    }
  }

  Topology(const Topology&) = delete;
  Topology& operator=(const Topology&) = delete;
  Topology(Topology&&) = delete;
  Topology& operator=(Topology&&) = delete;

  // Side-effect-free preflight. Existing slots remain held for the whole
  // proposed step, including slots listed as retiring, so entering keys can
  // only use slots that were free before this call. New slot payloads are the
  // caller's responsibility to initialize before dispatch.
  [[nodiscard]] PrepareResult prepare(std::span<const Key> keys) const {
    PrepareResult result;
    result.old_count = active_by_key_.size();
    result.requested_count = keys.size();
    result.capacity = capacity_;

    std::map<Key, std::int32_t> requested;
    for (const Key key : keys) {
      if (order_ == SlotOrder::Direct && !direct_slot(key).has_value()) {
        result.error = Error::KeyOutsideDirectBox;
        return result;
      }
      if (!has_representable_neighbors(key)) {
        result.error = Error::KeyNeighborOverflow;
        return result;
      }
      if (!requested.emplace(key, -1).second) {
        result.error = Error::DuplicateKey;
        return result;
      }
    }

    std::vector<Key> entering_keys;
    entering_keys.reserve(requested.size());
    for (auto& [key, slot] : requested) {
      const auto old = active_by_key_.find(key);
      if (old != active_by_key_.end()) {
        slot = old->second;
      } else {
        entering_keys.push_back(key);
      }
    }

    if (entering_keys.size() >
        std::numeric_limits<std::size_t>::max() - active_by_key_.size()) {
      result.error = Error::SlotCountOverflow;
      result.union_count = std::numeric_limits<std::size_t>::max();
      return result;
    }
    result.union_count = active_by_key_.size() + entering_keys.size();
    if (result.union_count > capacity_) {
      result.error = Error::UnionCapacityExceeded;
      return result;
    }

    Transaction transaction(this);
    transaction.base_version_ = version_;
    transaction.old_count_ = active_by_key_.size();
    transaction.current_count_ = requested.size();
    transaction.union_count_ = result.union_count;
    transaction.high_water_ = std::max(high_water_, result.union_count);
    transaction.slot_owners_.resize(capacity_);
    transaction.generations_ = generations_;

    std::vector<bool> held(capacity_, false);
    for (const auto& [key, slot] : active_by_key_) {
      (void)key;
      held[static_cast<std::size_t>(slot)] = true;
    }

    if (order_ == SlotOrder::Direct) {
      for (auto& [key, slot] : requested) {
        slot = *direct_slot(key);
      }
    } else {
      std::size_t candidate = 0;
      for (const Key key : entering_keys) {
        while (candidate < allocation_order_.size() &&
               held[static_cast<std::size_t>(allocation_order_[candidate])]) {
          ++candidate;
        }
        if (candidate == allocation_order_.size()) {
          // Union preflight makes this unreachable unless the ownership state
          // was corrupted. Keep it a reported error instead of indexing past it.
          result.error = Error::UnionCapacityExceeded;
          return result;
        }
        const std::int32_t slot = allocation_order_[candidate++];
        held[static_cast<std::size_t>(slot)] = true;
        requested.find(key)->second = slot;
      }
    }

    for (auto& [key, slot] : requested) {
      const auto old = active_by_key_.find(key);
      if (old == active_by_key_.end()) {
        if (transaction.generations_[static_cast<std::size_t>(slot)] ==
            std::numeric_limits<std::uint32_t>::max()) {
          result.error = Error::GenerationOverflow;
          return result;
        }
        ++transaction.generations_[static_cast<std::size_t>(slot)];
        transaction.entering_slots_.push_back(slot);
      }
      transaction.slot_owners_[static_cast<std::size_t>(slot)] = key;
      transaction.active_by_key_.emplace(key, slot);
      transaction.sorted_map_.push_back({key.x, key.y, key.z, slot});
    }

    for (const auto& [key, slot] : active_by_key_) {
      if (requested.find(key) == requested.end()) {
        transaction.retiring_slots_.push_back(slot);
      }
    }
    std::sort(transaction.entering_slots_.begin(),
              transaction.entering_slots_.end());
    std::sort(transaction.retiring_slots_.begin(),
              transaction.retiring_slots_.end());

    transaction.work_list_.reserve(keys.size());
    transaction.work_records_.reserve(keys.size());
    for (const Key key : keys) {
      const std::int32_t slot = requested.find(key)->second;
      transaction.work_list_.push_back(slot);
      transaction.work_records_.push_back({key.x, key.y, key.z, slot});
    }

    transaction.neighbors_by_slot_.resize(capacity_);
    for (const auto& [key, slot] : requested) {
      auto& row = transaction.neighbors_by_slot_[static_cast<std::size_t>(slot)];
      row.px = neighbor_slot(requested, key, 1, 0, 0);
      row.nx = neighbor_slot(requested, key, -1, 0, 0);
      row.py = neighbor_slot(requested, key, 0, 1, 0);
      row.ny = neighbor_slot(requested, key, 0, -1, 0);
      row.pz = neighbor_slot(requested, key, 0, 0, 1);
      row.nz = neighbor_slot(requested, key, 0, 0, -1);
      row.pad0 = -1;
      row.pad1 = -1;
    }

    result.transaction.emplace(std::move(transaction));
    return result;
  }

  // Commit after the synchronous step (or its last-use fence) completes. This
  // publishes the new map and makes retiring slots available to the next
  // prepare. expected_version is the current version observed by the caller.
  [[nodiscard]] CommitResult commit(Transaction&& transaction,
                                    std::uint64_t expected_version) {
    if (transaction.owner_ == nullptr) {
      return {Error::InvalidTransaction, version_};
    }
    if (transaction.owner_ != this) {
      return {Error::ForeignTransaction, version_};
    }
    if (expected_version != version_ || transaction.base_version_ != version_) {
      return {Error::StaleVersion, version_};
    }
    if (version_ == std::numeric_limits<std::uint64_t>::max()) {
      return {Error::VersionOverflow, version_};
    }

    active_by_key_ = std::move(transaction.active_by_key_);
    owners_ = std::move(transaction.slot_owners_);
    generations_ = std::move(transaction.generations_);
    high_water_ = transaction.high_water_;
    ++version_;
    return {Error::None, version_};
  }

  [[nodiscard]] std::size_t capacity() const noexcept { return capacity_; }
  [[nodiscard]] std::size_t current_count() const noexcept {
    return active_by_key_.size();
  }
  [[nodiscard]] std::size_t high_water() const noexcept { return high_water_; }
  [[nodiscard]] std::uint64_t version() const noexcept { return version_; }
  [[nodiscard]] SlotOrder slot_order() const noexcept { return order_; }
  [[nodiscard]] PoolDimensions dimensions() const noexcept { return dimensions_; }
  [[nodiscard]] Key direct_origin() const noexcept { return direct_origin_; }
  [[nodiscard]] std::span<const std::optional<Key>> slot_owners() const noexcept {
    return owners_;
  }
  [[nodiscard]] std::span<const std::uint32_t> generations() const noexcept {
    return generations_;
  }

 private:
  [[nodiscard]] static std::size_t checked_capacity(PoolDimensions dimensions) {
    if (dimensions.x == 0 || dimensions.y == 0 || dimensions.z == 0) {
      throw std::invalid_argument("world-air pool dimensions must be nonzero");
    }
    constexpr std::uint64_t max_slots =
        static_cast<std::uint64_t>(std::numeric_limits<std::int32_t>::max()) + 1;
    std::uint64_t count = dimensions.x;
    if (dimensions.y > max_slots / count) {
      throw std::overflow_error("world-air slot count does not fit signed IDs");
    }
    count *= dimensions.y;
    if (dimensions.z > max_slots / count) {
      throw std::overflow_error("world-air slot count does not fit signed IDs");
    }
    count *= dimensions.z;
    return static_cast<std::size_t>(count);
  }

  [[nodiscard]] bool direct_box_fits() const noexcept {
    const auto fits_axis = [](std::int32_t origin, std::uint32_t extent) {
      const std::int64_t last = static_cast<std::int64_t>(origin) + extent - 1;
      return last <= std::numeric_limits<std::int32_t>::max();
    };
    return fits_axis(direct_origin_.x, dimensions_.x) &&
           fits_axis(direct_origin_.y, dimensions_.y) &&
           fits_axis(direct_origin_.z, dimensions_.z);
  }

  [[nodiscard]] std::optional<std::int32_t> direct_slot(Key key) const noexcept {
    const std::int64_t dx = static_cast<std::int64_t>(key.x) - direct_origin_.x;
    const std::int64_t dy = static_cast<std::int64_t>(key.y) - direct_origin_.y;
    const std::int64_t dz = static_cast<std::int64_t>(key.z) - direct_origin_.z;
    if (dx < 0 || dy < 0 || dz < 0 || dx >= dimensions_.x ||
        dy >= dimensions_.y || dz >= dimensions_.z) {
      return std::nullopt;
    }
    const std::uint64_t slot =
        (static_cast<std::uint64_t>(dz) * dimensions_.y +
         static_cast<std::uint64_t>(dy)) *
            dimensions_.x +
        static_cast<std::uint64_t>(dx);
    return static_cast<std::int32_t>(slot);
  }

  [[nodiscard]] static bool add_offset(std::int32_t value, int offset,
                                       std::int32_t& result) noexcept {
    const std::int64_t sum = static_cast<std::int64_t>(value) + offset;
    if (sum < std::numeric_limits<std::int32_t>::min() ||
        sum > std::numeric_limits<std::int32_t>::max()) {
      return false;
    }
    result = static_cast<std::int32_t>(sum);
    return true;
  }

  [[nodiscard]] static bool has_representable_neighbors(Key key) noexcept {
    std::int32_t ignored{};
    return add_offset(key.x, 1, ignored) && add_offset(key.x, -1, ignored) &&
           add_offset(key.y, 1, ignored) && add_offset(key.y, -1, ignored) &&
           add_offset(key.z, 1, ignored) && add_offset(key.z, -1, ignored);
  }

  [[nodiscard]] static std::int32_t neighbor_slot(
      const std::map<Key, std::int32_t>& slots, Key key, int dx, int dy,
      int dz) noexcept {
    std::int32_t x{}, y{}, z{};
    if (!add_offset(key.x, dx, x) || !add_offset(key.y, dy, y) ||
        !add_offset(key.z, dz, z)) {
      return -1;
    }
    const auto it = slots.find(Key{x, y, z});
    return it == slots.end() ? -1 : it->second;
  }

  static void shuffle(std::vector<std::int32_t>& slots,
                      std::uint64_t seed) noexcept {
    std::uint64_t state = seed;
    const auto next = [&state]() {
      state += 0x9e3779b97f4a7c15ULL;
      std::uint64_t value = state;
      value = (value ^ (value >> 30)) * 0xbf58476d1ce4e5b9ULL;
      value = (value ^ (value >> 27)) * 0x94d049bb133111ebULL;
      return value ^ (value >> 31);
    };
    for (std::size_t i = slots.size(); i > 1; --i) {
      const std::size_t j = static_cast<std::size_t>(next() % i);
      std::swap(slots[i - 1], slots[j]);
    }
  }

  PoolDimensions dimensions_{};
  SlotOrder order_{SlotOrder::Linear};
  Key direct_origin_{};
  std::size_t capacity_{};
  std::vector<std::int32_t> allocation_order_;
  std::map<Key, std::int32_t> active_by_key_;
  std::vector<std::optional<Key>> owners_;
  std::vector<std::uint32_t> generations_;
  std::uint64_t version_{};
  std::size_t high_water_{};
};

}  // namespace world_air
