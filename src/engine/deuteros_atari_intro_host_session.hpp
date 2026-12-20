#pragma once

#include "engine/deuteros_atari_intro_entry_service.hpp"
#include "engine/deuteros_atari_intro_interrupt_trap.hpp"

#include <array>

namespace eon {

enum class DeuterosAtariIntroHostEventKind { key_down, key_up, focus_lost, focus_gained };

struct DeuterosAtariIntroHostEvent {
    std::uint64_t generation = 0, sequence = 0;
    DeuterosAtariIntroHostEventKind kind = DeuterosAtariIntroHostEventKind::key_down;
    // Host physical key index in the bounded SDL scancode domain.
    std::uint16_t key = 0;
    bool repeated = false;
};

enum class DeuterosAtariIntroHostDisposition { ignored, waiting, restored, rejected };

// An opt-in host policy for GEMDOS 7 (Crawcin). A fresh physical key-down
// delivers the virtual return. D0 is not fabricated: the source overwrites
// D0 before using it. This is not a recorded TOS execution.
class DeuterosAtariIntroHostSession {
public:
    [[nodiscard]] std::optional<DeuterosAtariIntroPresentation> begin(
        std::span<const std::uint8_t> bytes, const DeuterosAtariRawRangeLoadPlan& plan,
        const DeuterosAtariState1DisplayServiceBoundary& source,
        const DeuterosAtariDisplayStackWord& stack, DeuterosAtariVirtualDisplay display,
        bool enable_virtual_crawcin) {
        if (state_ || !enable_virtual_crawcin) return std::nullopt;
        auto frame = advance_deuteros_atari_virtual_display(bytes, plan, source, stack, display);
        if (!frame) return std::nullopt;
        last_sequence_ = display.sequence;
        state_ = DeuterosAtariIntroRestoreState{std::move(display), false};
        return frame;
    }

    [[nodiscard]] DeuterosAtariIntroHostDisposition submit(
        const DeuterosAtariIntroHostEvent& event, std::span<const std::uint8_t> bytes,
        const DeuterosAtariRawRangeLoadPlan& plan) {
        using Kind = DeuterosAtariIntroHostEventKind;
        using Result = DeuterosAtariIntroHostDisposition;
        if (!state_ || event.generation != state_->display.generation
            || event.sequence <= last_sequence_ || state_->restored)
            return Result::rejected;
        if (event.kind != Kind::key_down && event.kind != Kind::key_up
            && event.kind != Kind::focus_lost && event.kind != Kind::focus_gained)
            return Result::rejected;
        if ((event.kind == Kind::key_down || event.kind == Kind::key_up) && event.key >= held_.size())
            return Result::rejected;
        last_sequence_ = event.sequence;
        if (event.kind == Kind::focus_lost) {
            focused_ = false;
            held_.fill(false);
            return Result::ignored;
        }
        if (event.kind == Kind::focus_gained) {
            focused_ = true;
            return Result::ignored;
        }
        if (!focused_) return Result::ignored;
        if (event.kind == Kind::key_up) {
            held_[event.key] = false;
            return Result::ignored;
        }
        if (event.repeated || held_[event.key]) return Result::ignored;
        held_[event.key] = true;
        auto next = *state_;
        const auto restored = restore_deuteros_atari_intro_palette(bytes, plan,
            {event.generation, event.sequence, 7, true}, next);
        if (!restored) return Result::rejected;
        state_ = std::move(next);
        restore_ = restored;
        return Result::restored;
    }

    [[nodiscard]] const std::optional<DeuterosAtariIntroRestore>& restore() const { return restore_; }
    [[nodiscard]] const std::optional<DeuterosAtariIntroRestoreState>& state() const { return state_; }

    // Continue only with caller-owned vector, stack and XBIOS return receipts.
    // This does not issue a trap or infer a firmware result.
    [[nodiscard]] std::optional<DeuterosAtariIntroCopyReturn> advance_read(
        std::span<const std::uint8_t> disk, std::span<const std::uint8_t> state1,
        const DeuterosAtariRawRangeLoadPlan& plan, const DeuterosAtariIntroCallReturn& call,
        const DeuterosAtariIntroStackRange& stack, const DeuterosAtariIntroTrapReturn& trap_return,
        const DeuterosAtariIntroCopyStack& copy_stack, std::span<std::uint8_t> destination) {
        if (!restore_ || copy_ || !state_ || !state_->restored) return std::nullopt;
        const auto setup = project_deuteros_atari_intro_read_setup(state1, plan, *restore_, call);
        if (!setup) return std::nullopt;
        const auto trap = project_deuteros_atari_intro_trap_setup(state1, plan, *setup, stack);
        if (!trap) return std::nullopt;
        const auto branch = project_deuteros_atari_intro_read_branch(state1, plan, *trap, trap_return);
        if (!branch || branch->error_branch) return std::nullopt;
        const auto copied = copy_deuteros_atari_intro_stage(disk, state1, plan, *branch, copy_stack, destination);
        if (!copied) return std::nullopt;
        copy_ = copied;
        state_->display.sequence = copied->sequence;
        last_sequence_ = copied->sequence;
        return copied;
    }

    [[nodiscard]] const std::optional<DeuterosAtariIntroCopyReturn>& copy() const { return copy_; }

    [[nodiscard]] std::optional<DeuterosAtariIntroEntryResult> enter(
        std::span<const std::uint8_t> copied, const DeuterosAtariIntroEntryCpu& cpu) {
        if (!copy_ || entry_ || !state_) return std::nullopt;
        auto result = advance_deuteros_atari_intro_entry(copied, *copy_, cpu, last_sequence_);
        if (!result) return std::nullopt;
        entry_ = result;
        last_sequence_ = result->sequence;
        state_->display.sequence = result->sequence;
        return result;
    }

    [[nodiscard]] const std::optional<DeuterosAtariIntroEntryResult>& entry() const { return entry_; }

    [[nodiscard]] std::optional<DeuterosAtariIntroInterruptTrap> prepare_interrupt_trap(
        std::span<const std::uint8_t> copied, const DeuterosAtariIntroInterruptInput& input) {
        if (!entry_ || !copy_ || !state_ || interrupt_trap_ || input.sequence <= last_sequence_
            || copied.size() != 0x1200
            || to_hex(sha256(copied)) != "2489256511e857a4a1b20d413b4f869edaae1f4df7f62ce869e324cad40e81d7")
            return std::nullopt;
        const auto trap = prepare_deuteros_atari_intro_interrupt_trap(copied, *entry_, input);
        if (!trap) return std::nullopt;
        interrupt_trap_ = trap;
        last_sequence_ = trap->sequence;
        state_->display.sequence = trap->sequence;
        return trap;
    }

    [[nodiscard]] const std::optional<DeuterosAtariIntroInterruptTrap>& interrupt_trap() const {
        return interrupt_trap_;
    }

private:
    std::optional<DeuterosAtariIntroRestoreState> state_;
    std::optional<DeuterosAtariIntroRestore> restore_;
    std::optional<DeuterosAtariIntroCopyReturn> copy_;
    std::optional<DeuterosAtariIntroEntryResult> entry_;
    std::optional<DeuterosAtariIntroInterruptTrap> interrupt_trap_;
    std::array<bool, 512> held_{};
    std::uint64_t last_sequence_ = 0;
    bool focused_ = true;
};

} // namespace eon
