  [[nodiscard]] PrepareResult prepare(std::span<const Key> keys,
                                      bool with_neighbors = true) const {
    const auto old = committed_records();
    PrepareResult result;
    result.old_count = old.size();
    result.requested_count = keys.size();
    result.capacity = capacity_;

    const bool sorted = std::is_sorted(keys.begin(), keys.end());
    std::map<Key, bool> unordered_inputs;
    std::optional<Key> previous;
    for (const Key key : keys) {
      if (order_ == SlotOrder::Direct && !direct_slot(key)) {
        result.error = Error::KeyOutsideDirectBox;
        return result;
      }
      if (!has_representable_neighbors(key)) {
        result.error = Error::KeyNeighborOverflow;
        return result;
      }
      const bool duplicate = sorted ? previous == key : !unordered_inputs.emplace(key, true).second;
      if (duplicate) {
        result.error = Error::DuplicateKey;
        return result;
      }
      previous = key;
    }

    Transaction transaction(this);
    transaction.sorted_map_ = std::make_shared<std::vector<MapRecord>>();
    auto& records = *transaction.sorted_map_;
    records.reserve(keys.size());
    std::size_t old_index = 0;
    std::size_t entrant_count = 0;
    auto merge_key = [&](Key key) {
      while (old_index < old.size() && key_of(old[old_index]) < key) {
        transaction.retiring_slots_.push_back(old[old_index++].slot);
      }
      std::int32_t slot = -1;
      if (old_index < old.size() && key_of(old[old_index]) == key) {
        slot = old[old_index++].slot;
      } else {
        ++entrant_count;
      }
      records.push_back({key.x, key.y, key.z, slot});
    };
    if (sorted) {
      for (const Key key : keys) merge_key(key);
    } else {
      for (const auto& entry : unordered_inputs) merge_key(entry.first);
    }
    while (old_index < old.size()) {
      transaction.retiring_slots_.push_back(old[old_index++].slot);
    }

    if (entrant_count > std::numeric_limits<std::size_t>::max() - old.size()) {
      result.error = Error::SlotCountOverflow;
      result.union_count = std::numeric_limits<std::size_t>::max();
      return result;
    }
    result.union_count = old.size() + entrant_count;
    if (result.union_count > capacity_) {
      result.error = Error::UnionCapacityExceeded;
      return result;
    }

    transaction.base_version_ = version_;
    transaction.old_count_ = old.size();
    transaction.current_count_ = records.size();
    transaction.union_count_ = result.union_count;
    transaction.high_water_ = std::max(high_water_, result.union_count);
    transaction.slot_owners_.resize(capacity_);
    transaction.generations_ = generations_;
    transaction.entering_slots_.reserve(entrant_count);
    std::size_t next_free = 0;
    for (auto& record : records) {
      const auto key = key_of(record);
      if (record.slot < 0) {
        if (order_ == SlotOrder::Direct) {
          record.slot = *direct_slot(key);
        } else {
          // The cursor never revisits an allocated slot, and committed owners
          // include every retiring slot until its last use finishes.
          while (next_free < allocation_order_.size() && owners_[allocation_order_[next_free]]) {
            ++next_free;
          }
          if (next_free == allocation_order_.size()) {
            result.error = Error::UnionCapacityExceeded;
            return result;
          }
          record.slot = allocation_order_[next_free++];
        }
        auto& generation = transaction.generations_[record.slot];
        if (generation == std::numeric_limits<std::uint32_t>::max()) {
          result.error = Error::GenerationOverflow;
          return result;
        }
        ++generation;
        transaction.entering_slots_.push_back(record.slot);
      }
      transaction.slot_owners_[record.slot] = key;
    }
    std::sort(transaction.entering_slots_.begin(), transaction.entering_slots_.end());
    std::sort(transaction.retiring_slots_.begin(), transaction.retiring_slots_.end());

    if (!sorted) {
      transaction.work_records_.reserve(keys.size());
      for (const Key key : keys) {
        const auto record = std::lower_bound(records.begin(), records.end(), key,
            [](const MapRecord& candidate, Key value) { return key_of(candidate) < value; });
        transaction.work_records_.push_back(*record);
      }
    }
    transaction.work_list_.reserve(keys.size());
    for (const auto& record : transaction.work_records()) transaction.work_list_.push_back(record.slot);
    if (with_neighbors) transaction.neighbors_by_slot_ = build_face_rows(records, capacity_);
    result.transaction.emplace(std::move(transaction));
    return result;
  }
