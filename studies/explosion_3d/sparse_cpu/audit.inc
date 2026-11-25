template <typename T>
std::string digest(std::span<const T> objects) {
    const auto bytes = std::as_bytes(objects);
    std::array<unsigned char,SHA256_DIGEST_LENGTH> hash{};
    if (!SHA256(reinterpret_cast<const unsigned char*>(bytes.data()), bytes.size(), hash.data())) {
        throw std::runtime_error("metadata digest failed");
    }
    constexpr std::string_view digits = "0123456789abcdef";
    std::string result;
    result.reserve(hash.size()*2);
    for (const auto byte : hash) {
        result.push_back(digits[byte >> 4]);
        result.push_back(digits[byte & 15]);
    }
    return result;
}

Json topology_audit(const Tx& tx, bool air) {
    Json audit = {
        {"sorted",digest(tx.sorted_map())}, {"work",digest(tx.work_records())},
        {"work_list",digest(tx.work_list())}, {"generations",digest(tx.generations())},
        {"entering",digest(tx.entering_slots())}, {"retiring",digest(tx.retiring_slots())},
    };
    if (air) audit["faces"] = digest(tx.neighbors_by_slot());
    return audit;
}

Json admission_audit(const Admission& next) {
    static_assert(sizeof(activation::QuietAge) == 16 && sizeof(Key) == 12);
    const auto& plan = next.plan;
    return {
        {"air",topology_audit(*next.air.transaction,true)},
        {"fine",topology_audit(*next.fine.transaction,false)},
        {"source_indices",digest(std::span<const U32>(next.indices))},
        {"source_ranges",digest(std::span<const std::array<U32,2>>(next.ranges))},
        {"needed_air",digest(std::span<const Key>(plan.needed_air))},
        {"needed_fine",digest(std::span<const Key>(plan.needed_fine))},
        {"quiet_ages",digest(std::span<const activation::QuietAge>(plan.proposed_quiet_ages))},
        {"dropped_mass",plan.dropped_optical.dropped_optical_mass},
        {"dropped_keys",plan.dropped_optical.dropped_fine_tile_count},
    };
}
