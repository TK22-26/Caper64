#pragma once
#include "scooby/ui_text.hpp"
#include <RmlUi/Core.h>

namespace scooby::launcher {
// Use RmlUi's text-node hook on both native backends. Attributes (actions,
// IDs, paths and form values) never pass through the translation catalog.
template<class Backend>
struct LocalizedSystem : Backend {
    using Backend::Backend;
    int TranslateString(Rml::String& out, const Rml::String& in) override {
        out = in;
        if (!ui::language()) return 0;
        constexpr auto spaces = " \r\n\t";
        const auto first = in.find_first_not_of(spaces);
        if (first == Rml::String::npos) return 0;
        const auto size = in.find_last_not_of(spaces) - first + 1;
        const auto key = std::string_view(in).substr(first, size);
        auto localized = ui::tr(key);
        if (localized == key) return 0;
        // Translations are text. Keep untrusted markup out of the parser.
        out.replace(first, size, Rml::StringUtilities::EncodeRml(localized));
        return 1;
    }
};

// Popups and controls are rebuilt on a language change. Refresh the static
// labels in place to keep the home animation and the current focus intact.
inline void refresh_labels(Rml::ElementDocument& doc) {
    if (doc.GetAttribute<int>("data-language", -1) == ui::language()) return;
    doc.SetAttribute("data-language", ui::language());
    doc.SetClass("localized", ui::language() != 0);
    doc.SetClass("cjk", ui::language() == 1 || ui::language() == 6 || ui::language() == 9);
    Rml::ElementList labels;
    doc.QuerySelectorAll(labels, "[data-label]");
    for (auto* element : labels)
        element->SetInnerRML(element->GetAttribute<Rml::String>("data-label", ""));
}
} // namespace scooby::launcher
