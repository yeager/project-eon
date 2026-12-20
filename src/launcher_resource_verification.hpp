#pragma once

#include <filesystem>
#include <iosfwd>

namespace eon {

// Decode installed launcher resources without opening game media or a window.
// The executable base must be absolute. No developer/source fallback is used.
int verify_launcher_resources(const std::filesystem::path& executable_base, std::ostream& out,
    std::ostream& errors);

} // namespace eon
