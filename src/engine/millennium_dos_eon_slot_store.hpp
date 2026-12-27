#pragma once

#include "engine/millennium_dos_save_loader_transaction.hpp"
#include "engine/millennium_dos_save_writer_projection.hpp"
#include "engine/millennium_dos_eon_slot_files.hpp"
#include <array>

namespace eon {

// Eon policy. Persistence is opt-in and uses a separate Eon directory.
// DOS filenames and original-media handles are never opened by this store.
class MillenniumDosEonSlotStore {
public:
    void configure_directory(std::filesystem::path directory) {
        files_.emplace(std::move(directory));
        slots_ = {};
        for (unsigned slot = 1; slot <= slots_.size(); ++slot)
            slots_[slot - 1U] = files_->read(slot);
    }

    [[nodiscard]] bool persist(std::uint8_t slot) const {
        const auto* bytes = find(slot);
        return bytes && (!files_ || files_->write(slot, *bytes));
    }

    [[nodiscard]] bool has_unreadable_files() const {
        if (!files_) return false;
        for (unsigned slot = 1; slot <= slots_.size(); ++slot)
            if (files_->contains(slot) && !slots_[slot - 1U]) return true;
        return false;
    }

    [[nodiscard]] bool capture(std::uint8_t slot, std::span<const std::uint8_t> game,
        const NativeRuntimeMemory& memory, std::uint16_t cs) {
        if (slot < 1 || slot > slots_.size()) return false;
        auto bytes = project_millennium_dos_save_writer(game, memory, cs);
        if (!bytes) return false;
        slots_[slot - 1U] = std::move(*bytes);
        return true;
    }

    [[nodiscard]] const std::vector<std::uint8_t>* find(std::uint8_t slot) const {
        if (slot < 1 || slot > slots_.size() || !slots_[slot - 1U]) return nullptr;
        return &*slots_[slot - 1U];
    }

    // The caller supplies the independently established far allocation,
    // direction policy and returned virtual close handle. Restoration is
    // atomic and ends at the existing loader's $c955 boundary.
    [[nodiscard]] bool restore(std::uint8_t slot, NativeRuntimeMemory& memory,
        std::uint16_t cs, std::span<const std::uint8_t> game,
        const MillenniumDosSaveLoadInputs& inputs) const {
        const auto* bytes = find(slot);
        if (!bytes) return false;
        const MillenniumDosSaveSession save(*bytes);
        return restore_millennium_dos_save_transaction(save, memory, cs, game, inputs);
    }

private:
    std::array<std::optional<std::vector<std::uint8_t>>, 4> slots_;
    std::optional<MillenniumDosEonSlotFiles> files_;
};

} // namespace eon
