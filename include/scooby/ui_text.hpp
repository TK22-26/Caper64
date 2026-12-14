#pragma once
#include <string>
#include <string_view>

namespace scooby::ui {
// Select at the start of a frame. Each rendering thread owns its selection.
void set_language(int index);
int language();

// English source text is the lookup key. Unknown strings pass through so a
// missing entry never hides an action. Arguments are plain text, never markup.
std::string tr(std::string_view key);
std::string format(std::string_view key, std::string_view first, std::string_view second = {});
} // namespace scooby::ui
