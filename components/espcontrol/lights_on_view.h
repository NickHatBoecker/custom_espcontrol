#pragma once

#include <string>
#include <string_view>

#include "open_entities_view.h"

// Presentation and list rules shared by the pooled card, its popup and the
// legacy card. No LVGL or Home Assistant dependencies.
namespace espcontrol::lights_on {

using open_entities::Translate;
using open_entities::parse_count;

// The "one" caption applies to exactly one light, "other" to everything else.
// Without a configured caption the localized word for "on" is used.
inline std::string_view caption(int count, std::string_view one, std::string_view other,
                                Translate translate) {
  const std::string_view chosen = count == 1 ? one : other;
  if (!chosen.empty()) return chosen;
  const char *value = translate ? translate("On") : nullptr;
  return value ? value : "On";
}

struct Light {
  std::string_view entity;
  std::string_view name;
};

// Reads the next "entity_id|name" line. Lines without an entity id are skipped.
inline bool next_light(std::string_view &rest, Light &light) {
  while (!rest.empty()) {
    const size_t end = rest.find('\n');
    const std::string_view line = rest.substr(0, end);
    rest = end == std::string_view::npos ? std::string_view{} : rest.substr(end + 1);
    const size_t split = line.find('|');
    const std::string_view entity = line.substr(0, split);
    if (entity.find('.') == std::string_view::npos || entity.find_first_of(", ") != std::string_view::npos)
      continue;
    light.entity = entity;
    light.name = split == std::string_view::npos || split + 1 == line.size()
      ? entity : line.substr(split + 1);
    return true;
  }
  return false;
}

// Every listed entity, comma separated, as one Home Assistant action accepts it.
inline std::string entity_list(std::string_view text) {
  std::string out;
  Light light;
  while (next_light(text, light)) {
    if (!out.empty()) out += ',';
    out += light.entity;
  }
  return out;
}

// Never cuts a line in half: a partial entity id would make the action fail.
inline std::string_view whole_lines(std::string_view text, size_t max_length) {
  if (text.size() <= max_length) return text;
  const size_t end = text.rfind('\n', max_length);
  return end == std::string_view::npos ? std::string_view{} : text.substr(0, end);
}

}  // namespace espcontrol::lights_on
