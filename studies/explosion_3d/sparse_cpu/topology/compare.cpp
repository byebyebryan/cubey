#include "generated/topology.h"

#include <iostream>
#include <random>
#include <set>
#include <tuple>

namespace {
using world_air::Key;
using world_air::SlotOrder;
using world_air::Topology;

void check(bool condition, const char* message) {
  if (!condition) throw std::runtime_error(message);
}

template <class A, class B>
bool equal(const A& a, const B& b) {
  return std::ranges::equal(a, b);
}

void compare_result(const Topology::PrepareResult& control, const cpu_topology::Topology::PrepareResult& trial) {
  check(control.error == trial.error && control.old_count == trial.old_count &&
        control.requested_count == trial.requested_count && control.union_count == trial.union_count &&
        control.capacity == trial.capacity && bool(control.transaction) == bool(trial.transaction),
        "preflight, counts or error differ");
  if (!control.transaction) return;
  const auto& a = *control.transaction;
  const auto& b = *trial.transaction;
  check(a.base_version() == b.base_version() && a.current_count() == b.current_count() &&
        a.high_water() == b.high_water() && a.union_count() == b.union_count(), "transaction counters differ");
  const auto same_record = [](const auto& x, const auto& y) {
    return cpu_topology::key_of(x) == cpu_topology::key_of(y) && x.slot == y.slot;
  };
  check(std::ranges::equal(a.sorted_map(), b.sorted_map(), same_record), "sorted mapping differs");
  check(std::ranges::equal(a.work_records(), b.work_records(), same_record), "work record order differs");
  check(equal(a.work_list(), b.work_list()), "work list differs");
  check(equal(a.entering_slots(), b.entering_slots()) && equal(a.retiring_slots(), b.retiring_slots()),
        "enter/retire slots differ");
  check(equal(a.slot_owners(), b.slot_owners()) && equal(a.generations(), b.generations()),
        "owner/generation arrays differ");
  const auto same_neighbors = [](const auto& x, const auto& y) {
    return std::tie(x.px,x.nx,x.py,x.ny,x.pz,x.nz,x.pad0,x.pad1) ==
           std::tie(y.px,y.nx,y.py,y.ny,y.pz,y.nz,y.pad0,y.pad1);
  };
  auto rows = b.neighbors_by_slot();
  const auto rebuilt = rows.empty() ? cpu_topology::build_face_rows(b.sorted_map(), b.slot_owners().size())
                                    : std::vector<world_air::NeighborRow>{};
  if (rows.empty()) rows = rebuilt;
  check(std::ranges::equal(a.neighbors_by_slot(), rows, same_neighbors), "face rows differ");
}

void exercise(SlotOrder order) {
  constexpr world_air::PoolDimensions size{8, 5, 8};
  constexpr Key origin{-4,-2,-4};
  Topology control(size, order, origin);
  cpu_topology::Topology trial(size, order, origin);
  std::mt19937 rng(0x43554245);
  auto do_request = [&](std::vector<Key> keys, int step) {
    const bool rows = step % 3 != 0;
    auto requested = control.prepare(keys);
    auto candidate = trial.prepare(keys, rows);
    compare_result(requested, candidate);
    check(control.version() == trial.version() && equal(control.generations(), trial.generations())
        && equal(control.slot_owners(), trial.slot_owners()), "prepare mutated committed state");
    if (!requested) return;
    auto stale_a = control.prepare(keys);
    auto stale_b = trial.prepare(keys, rows);
    auto before_version = control.version();
    const auto ca = control.commit(std::move(*requested.transaction),before_version);
    const auto cb = trial.commit(std::move(*candidate.transaction),before_version);
    check(ca.error == cb.error && ca.version == cb.version, "commit differs");
    check(control.version() == trial.version() && control.high_water() == trial.high_water()
        && equal(control.generations(), trial.generations()) && equal(control.slot_owners(), trial.slot_owners()),
        "new committed state differs");
    check(control.commit(std::move(*stale_a.transaction),before_version).error ==
          trial.commit(std::move(*stale_b.transaction),before_version).error, "stale behavior differs");
  };
  constexpr auto end = std::numeric_limits<std::int32_t>::max();
  const Key near_upper{end-1, 0, 0};
  const Key upper{end, 0, 0};
  const Key lower{std::numeric_limits<std::int32_t>::min(),0,0};
  do_request({{-2,0,0},{-1,0,0},{0,0,0},{0,1,0},{0,0,1}}, 0);
  do_request({{-2,0,0},{-2,0,0},upper}, 1);
  do_request({{1,0,0},{0,0,0},upper,{1,0,0}}, 2);
  do_request({lower,{0,0,0}}, 3);
  do_request({near_upper}, 4);
  for (int step=5; step<225; ++step) {
    std::set<Key> set;
    const auto requested = step % 13 == 0 ? 0 : 16 + rng()%200;
    while (set.size() < requested) {
      const int x = int(rng()%8)-4, y = int(rng()%5)-2, z = int(rng()%8)-4;
      set.emplace(Key{x + (order == SlotOrder::Direct || step%9!=0 ? 0 : 30000), y, z});
    }
    std::vector<Key> keys(set.begin(), set.end());
    if (step % 2 == 0) std::shuffle(keys.begin(), keys.end(), rng);
    do_request(std::move(keys), step);
  }
  auto candidate = trial.prepare({});
  cpu_topology::Topology foreign(size, order, origin);
  check(foreign.commit(std::move(*candidate.transaction),0).error == world_air::Error::ForeignTransaction,
        "foreign proposal accepted");
  do_request({}, 225);
}

void capacity_retry() {
  Topology control({2, 1, 1});
  cpu_topology::Topology trial({2, 1, 1});
  const std::array initial{Key{-1,0,0},Key{0,0,0}};
  auto a = control.prepare(initial);
  auto b = trial.prepare(initial);
  compare_result(a,b);
  check(bool(control.commit(std::move(*a.transaction),0)) && bool(trial.commit(std::move(*b.transaction),0)),
        "initial admission rejected");
  const std::array failure{Key{0,0,0},Key{1,0,0}};
  auto reject_a = control.prepare(failure);
  auto reject_b = trial.prepare(failure);
  compare_result(reject_a,reject_b);
  check(reject_b.error == world_air::Error::UnionCapacityExceeded && trial.version() == 1,
        "capacity rejection changed topology");
  const std::array retreat{Key{0,0,0}};
  a = control.prepare(retreat);
  b = trial.prepare(retreat);
  compare_result(a,b);
  check(bool(control.commit(std::move(*a.transaction),1)) && bool(trial.commit(std::move(*b.transaction),1)),
        "retirement rejected");
  compare_result(control.prepare(failure), trial.prepare(failure));
}
} // namespace

int main() {
  for (auto order : {SlotOrder::Linear, SlotOrder::Shuffled, SlotOrder::Direct}) exercise(order);
  capacity_retry();
  std::cout << "Sorted topology parity passed in all three placement modes\n";
}
