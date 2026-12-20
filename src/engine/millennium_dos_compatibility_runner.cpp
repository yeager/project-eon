#include "engine/millennium_dos_compatibility_runner.hpp"

#include <stdexcept>

namespace eon {

MillenniumDosCompatibilityRunner::MillenniumDosCompatibilityRunner(
    const std::uint64_t generation, const std::uint64_t entry_sequence,
    const std::uint16_t code_segment,
    const std::uint16_t title_arena_end_segment)
    : generation_(generation), last_sequence_(entry_sequence),
      code_segment_(code_segment), paragraph_arena_(generation),
      title_paragraph_arena_(generation, 0x3000, title_arena_end_segment) {
  if (generation == 0 || entry_sequence == 0 || code_segment == 0)
    throw std::runtime_error(
        "Invalid Millennium DOS compatibility process context");
}
bool MillenniumDosCompatibilityRunner::accepts(
    const std::uint64_t sequence) const {
  return sequence != 0 && sequence == last_sequence_ + 1;
}
void MillenniumDosCompatibilityRunner::commit(const std::uint64_t sequence) {
  if (!accepts(sequence))
    throw std::runtime_error("Detached compatibility-runner sequence");
  last_sequence_ = sequence;
}
void MillenniumDosCompatibilityRunner::record_automatic_operation() {
  commit(next_sequence());
  ++automatic_operation_count_;
}
void MillenniumDosCompatibilityRunner::synchronize_external_sequence(
    const std::uint64_t sequence) {
  if (sequence < last_sequence_)
    throw std::runtime_error("Stale compatibility external sequence");
  last_sequence_ = sequence;
}
MillenniumDosParagraphAllocationResult
MillenniumDosCompatibilityRunner::allocate_paragraphs(
    const std::uint32_t paragraph_count) {
  auto result = paragraph_arena_.allocate(paragraph_count);
  if (result.allocation)
    record_automatic_operation();
  return result;
}
MillenniumDosParagraphAllocationResult
MillenniumDosCompatibilityRunner::allocate_title_paragraphs(
    const std::uint32_t paragraph_count) {
  auto result = title_paragraph_arena_.allocate(paragraph_count);
  if (result.allocation)
    record_automatic_operation();
  return result;
}
MillenniumDosParagraphResizeResult
MillenniumDosCompatibilityRunner::resize_title_paragraphs(
    const std::uint16_t segment, const std::uint16_t paragraph_count) {
  auto result = title_paragraph_arena_.resize_exact(segment, paragraph_count);
  record_automatic_operation();
  return result;
}
bool MillenniumDosCompatibilityRunner::owns_title_paragraph_segment(
    const std::uint16_t segment) const noexcept {
  return title_paragraph_arena_.owns_segment(segment);
}
bool MillenniumDosCompatibilityRunner::retain_title_resident(const std::uint16_t segment) {
  if (!title_paragraph_arena_.retain_resident(segment)) return false;
  record_automatic_operation();
  return true;
}
MillenniumDosParagraphArenaCheckpoint
MillenniumDosCompatibilityRunner::title_paragraph_arena_checkpoint() const {
  return title_paragraph_arena_.checkpoint();
}
std::uint16_t
MillenniumDosCompatibilityRunner::remaining_title_paragraphs() const {
  return title_paragraph_arena_.remaining_contiguous();
}
MillenniumDosCompatibilityRunnerCheckpoint
MillenniumDosCompatibilityRunner::checkpoint(
    const MillenniumDosSoundDriverLoadState state,
    const MillenniumDosSoundDriverLoadBoundary boundary,
    std::string error) const {
  const bool terminal =
      state == MillenniumDosSoundDriverLoadState::title_exec_requested;
  return {generation_,
          last_sequence_,
          code_segment_,
          state,
          boundary,
          true,
          terminal,
          compatibility_file_handle_,
          automatic_operation_count_,
          std::move(error),
          paragraph_arena_.checkpoint(),
          title_paragraph_arena_.checkpoint(),
          std::nullopt};
}

} // namespace eon
