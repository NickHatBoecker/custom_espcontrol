#pragma once

#include <cstring>
#include <string_view>

// Presentation rules shared by the pooled card, its popup and the legacy card.
// No LVGL or Home Assistant dependencies.
namespace espcontrol::open_entities {

using Translate = const char *(*)(const char *);

// Sensor state: -1 when it is not a whole non-negative number.
inline int parse_count(std::string_view text) {
  if (text.empty() || text.size() > 4) return -1;
  int count = 0;
  for (char c : text) {
    if (c < '0' || c > '9') return -1;
    count = count * 10 + (c - '0');
  }
  return count;
}

// The "one" caption applies to exactly one open item, "other" to everything else.
// Without a configured caption the localized word for "open" is used.
inline std::string_view caption(int count, std::string_view one, std::string_view other,
                                Translate translate) {
  const std::string_view chosen = count == 1 ? one : other;
  if (!chosen.empty()) return chosen;
  const char *value = translate ? translate("state_open") : nullptr;
  return value && std::strcmp(value, "state_open") != 0 ? value : "Open";
}

}  // namespace espcontrol::open_entities
