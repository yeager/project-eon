#pragma once

#include "engine/deuteros_amiga_research_disk_identity_eon.hpp"

namespace eon {

// Eon's host disk picker represents the original $3881a prompt. The
// original waits for a release and then any nonzero key before retrying
// $3880a. A host choice explicitly selects unit 0 and requests that retry.
// No original key, prompt rendering or physical disk operation is observed.
struct DeuterosResearchDiskPromptEon {
    std::uint64_t generation = 0, last_choice_sequence = 0;
    std::size_t memory_revision = 0;
    std::uint32_t project = 0, stop_before_address = 0x3881a;
    std::uint32_t source_stream = 0x1dc8b;
    bool awaiting_host_choice = false, original_input_observed = false;
};

struct DeuterosResearchDiskChoiceEon {
    bool accepted = false;
    std::string error;
    DeuterosResearchDiskIdentityEon identity;
    std::optional<DeuterosResearchDiskPromptEon> prompt;
};

struct DeuterosResearchDiskPromptSessionEon {
    DeuterosResearchSpecialResumeEon previous;
    DeuterosResearchDiskPromptEon prompt;
};

[[nodiscard]] inline bool deuteros_research_disk_prompt_source_owned(const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    return read(memory, 0x1f97c, 4) == 0x1c482
        && read(memory, 0x1c728, 2) == 0x1809
        && matches(memory, 0x3881a, 0x26, "b9f341711042fc900e5a598b87d1b2f60d56394bebe7ba4f6c29392fd4754a7f")
        && matches(memory, 0x1fbb2, 0x1c, "622090f4f52fab3870d874c99e11bcf35009c9800965391929d2f0856515293c")
        && matches(memory, 0x1f238, 0x22, "9c0ffcff9d88feedca2b8079b14f5a32fb51dac94bee60e1c477c746e7c6c4f0")
        && matches(memory, 0x1dc8b, 92, "4f32fc5134eabf1984370cc28bfa2b15bf65b8068d966268fd37ce8127a5f8a6")
        && matches(memory, 0x2daa4, 0x9c, "fad698a1b7931315d7b0adefd35c7c3884860fe4746a80fc4166b0d50791a1ed")
        && matches(memory, 0x2d688, 12, "b3d50eaf8bd12ed6fecf5b03a57afeeca55eec1f63cfe53076a32f6c327ee68f");
}

// Stop at the source prompt. The UI can present the existing localized
// prompt.insert-deuteros, prompt.data-disk-drive and prompt.press-any-key
// labels while waiting for an explicit host selection.
[[nodiscard]] inline std::optional<DeuterosResearchDiskPromptEon>
open_deuteros_research_disk_prompt(const DeuterosResearchSpecialResumeEon& previous,
    const DeuterosResearchDiskIdentityEon& identity, std::uint64_t generation,
    const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    if (!previous.accepted || previous.original_execution_observed
        || previous.stop_before_address != 0x37e18 || (previous.project != 13 && previous.project != 25)
        || !generation || !identity.accepted || !identity.eon_read_completed || identity.matched
        || identity.original_doio_observed || identity.original_input_observed
        || identity.stop_before_address != 0x3881a || identity.signature != 0x4452f018
        || read(memory, 0x206a8, 4) != identity.signature
        || !deuteros_research_disk_prompt_source_owned(memory)) return std::nullopt;
    DeuterosResearchDiskPromptEon prompt;
    prompt.generation = generation;
    prompt.project = previous.project;
    prompt.memory_revision = memory.revision();
    prompt.awaiting_host_choice = true;
    return prompt;
}

// A wrong admitted disk repeats the prompt. A matching disk returns the
// actual signature result at $37d74. Reject stale choices without modifying
// memory. The caller retains the immutable media backing for each choice.
[[nodiscard]] inline DeuterosResearchDiskChoiceEon
choose_deuteros_research_disk(const DeuterosResearchSpecialResumeEon& previous,
    const DeuterosResearchDiskPromptEon& prompt, std::uint64_t choice_sequence,
    const DeuterosResearchMountedDiskEon& selected, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchDiskChoiceEon result;
    if (!prompt.generation || !prompt.awaiting_host_choice || prompt.original_input_observed
        || prompt.stop_before_address != 0x3881a || prompt.source_stream != 0x1dc8b
        || prompt.memory_revision != memory.revision()
        || prompt.project != previous.project || !choice_sequence || choice_sequence <= prompt.last_choice_sequence
        || read(memory, 0x206a8, 4) != 0x4452f018 || !deuteros_research_disk_prompt_source_owned(memory)) {
        result.error = "Deuteros Research disk choice is outside the owned prompt boundary";
        return result;
    }
    auto next = memory;
    result.identity = advance_deuteros_research_disk_identity(previous, prompt.generation, selected, next);
    if (!result.identity.accepted) { result.error = result.identity.error; return result; }
    if (!result.identity.matched) {
        result.prompt = open_deuteros_research_disk_prompt(previous, result.identity, prompt.generation, next);
        if (!result.prompt) { result.error = "Deuteros Research disk prompt could not be reopened"; return result; }
        result.prompt->last_choice_sequence = choice_sequence;
    }
    memory = std::move(next);
    result.accepted = true;
    return result;
}

} // namespace eon
