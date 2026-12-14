#include "scooby/ui_text.hpp"
#include "scooby/languages.hpp"

#include <iterator>
#include <unordered_map>

namespace scooby::ui {
namespace {
constexpr const char* en[] = {
#include "scooby/ui/en.inc"
};
constexpr const char* zh[] = {
#include "scooby/ui/zh-Hans.inc"
};
constexpr const char* ru[] = {
#include "scooby/ui/ru.inc"
};
constexpr const char* es[] = {
#include "scooby/ui/es.inc"
};
constexpr const char* pt[] = {
#include "scooby/ui/pt-BR.inc"
};
constexpr const char* de[] = {
#include "scooby/ui/de.inc"
};
constexpr const char* ja[] = {
#include "scooby/ui/ja.inc"
};
constexpr const char* fr[] = {
#include "scooby/ui/fr.inc"
};
constexpr const char* pl[] = {
#include "scooby/ui/pl.inc"
};
constexpr const char* ko[] = {
#include "scooby/ui/ko.inc"
};
template <size_t Count>
constexpr const char* const* checked(const char* const (&strings)[Count]) {
    static_assert(Count == std::size(en), "Every UI language must have the same keys");
    return strings;
}
constexpr const char* const* catalogs[] = {
    checked(en), checked(zh), checked(ru), checked(es), checked(pt),
    checked(de), checked(ja), checked(fr), checked(pl), checked(ko)
};
static_assert(std::size(catalogs) == frontend::language_codes.size());
thread_local int selected = 0;

std::string_view translated(std::string_view key) {
    if (!selected || key.empty()) return key;
    static const auto indices = [] {
        std::unordered_map<std::string_view, size_t> table;
        table.reserve(std::size(en));
        for (size_t i = 0; i < std::size(en); ++i) table.emplace(en[i], i);
        return table;
    }();
    const auto it = indices.find(key);
    return it == indices.end() ? key : std::string_view(catalogs[selected][it->second]);
}
} // namespace

void set_language(int index) {
    selected = index >= 0 && size_t(index) < std::size(catalogs) ? index : 0;
}

int language() { return selected; }

std::string tr(std::string_view key) { return std::string(translated(key)); }

std::string format(std::string_view key, std::string_view first, std::string_view second) {
    const auto value = translated(key);
    std::string result;
    result.reserve(value.size() + first.size() + second.size());
    for (size_t i = 0; i < value.size();) {
        if (i + 2 < value.size() && value[i] == '{' && value[i + 2] == '}' &&
            (value[i + 1] == '0' || value[i + 1] == '1')) {
            result += value[i + 1] == '0' ? first : second;
            i += 3;
        } else {
            result += value[i++];
        }
    }
    return result;
}
} // namespace scooby::ui
