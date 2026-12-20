#include "engine/millennium_dos_sibm_irq0_model.hpp"

#include <cassert>

int main() {
    using namespace eon;
    assert(!admit_millennium_dos_sibm_irq0_source({}));
    const auto default_period = millennium_dos_sibm_pit_period(0);
    assert(default_period.programmed_divisor == 0 && default_period.accumulator_increment == 0xffff);
    const auto period = millennium_dos_sibm_pit_period(1234);
    assert(period.programmed_divisor == 1234 && period.accumulator_increment == 1234);
    assert(!project_millennium_dos_sibm_playback_pit_setup(0));
    assert(!project_millennium_dos_sibm_playback_pit_setup(18));
    const auto minimum = project_millennium_dos_sibm_playback_pit_setup(19);
    assert(minimum && minimum->divisor == 62798 && minimum->accumulator_increment == 62798);
    const auto typical = project_millennium_dos_sibm_playback_pit_setup(11025);
    assert(typical && typical->divisor == 108 && typical->source_word == 11025);
    const auto maximum = project_millennium_dos_sibm_playback_pit_setup(65535);
    assert(maximum && maximum->divisor == 18);
    auto step = step_millennium_dos_sibm_irq0(0, 0xffff);
    assert(step.chain_prior_irq0 && step.accumulator == 0);
    step = step_millennium_dos_sibm_irq0(0xfffe, 2);
    assert(step.chain_prior_irq0 && step.accumulator == 1);
    step = step_millennium_dos_sibm_irq0(0xfffd, 1);
    assert(!step.chain_prior_irq0 && step.accumulator == 0xfffe);
    step = step_millennium_dos_sibm_irq0(0xffff, 0xffff);
    assert(step.chain_prior_irq0 && step.accumulator == 0xffff);
    unsigned accumulator = 0, chains = 0;
    for (unsigned i = 0; i < 65535; ++i) {
        step = step_millennium_dos_sibm_irq0(static_cast<std::uint16_t>(accumulator), 1234);
        accumulator = step.accumulator;
        chains += step.chain_prior_irq0;
    }
    assert(chains == 1234 && accumulator == 0);
}
