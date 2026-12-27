#pragma once

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string_view>

#include "weather_daily_forecast.h"

// Presentation rules shared by the pooled card, its popup and the legacy card.
// No LVGL or Home Assistant dependencies.
namespace espcontrol::waste {

using Translate = const char *(*)(const char *);

inline const char *translated(Translate translate, const char *key) {
  const char *value = translate ? translate(key) : nullptr;
  return value ? value : key;
}

// days_until attribute: -1 when missing or not a whole non-negative number.
inline int parse_days(std::string_view text) {
  if (text.empty() || text.size() > 4) return -1;
  int days = 0;
  for (char c : text) {
    if (c < '0' || c > '9') return -1;
    days = days * 10 + (c - '0');
  }
  return days;
}

// "#RRGGBB" or "RRGGBB".
inline bool parse_color(std::string_view text, uint32_t &color) {
  if (!text.empty() && text.front() == '#') text.remove_prefix(1);
  if (text.size() != 6) return false;
  uint32_t value = 0;
  for (char c : text) {
    const int digit = c >= '0' && c <= '9' ? c - '0'
                      : c >= 'a' && c <= 'f' ? c - 'a' + 10
                      : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
    if (digit < 0) return false;
    value = value * 16 + digit;
  }
  color = value;
  return true;
}

// "Mo, 28.12." from an ISO date, using the localized weekday abbreviation.
inline bool format_date(char *out, size_t size, std::string_view iso, Translate translate) {
  if (iso.size() < 10 || iso[4] != '-' || iso[7] != '-') return false;
  char date[11]{};
  std::memcpy(date, iso.data(), 10);
  const int month = std::atoi(date + 5);
  const int day = std::atoi(date + 8);
  if (month < 1 || month > 12 || day < 1 || day > 31) return false;
  const char *weekday = translated(translate, weather::WEEKDAY_LABELS[weather::weekday(date)]);
  size_t length = std::strlen(weekday);
  if (length && weekday[length - 1] == '.') --length;
  std::snprintf(out, size, "%.*s, %d.%d.", static_cast<int>(length), weekday, day, month);
  return true;
}

// Card title: Today, Tomorrow, the date, or "--" without usable data.
inline void format_title(char *out, size_t size, std::string_view iso, int days, Translate translate) {
  char date[32];
  if (days < 0 || !format_date(date, sizeof(date), iso, translate))
    std::snprintf(out, size, "--");
  else if (days <= 1)
    std::snprintf(out, size, "%s", translated(translate, days == 0 ? "Today" : "Tomorrow"));
  else
    std::snprintf(out, size, "%s", date);
}

// Dark highlight colours (black residual waste bin) would vanish on the black
// screen background, so they get a light border.
inline bool color_needs_border(uint32_t color) {
  const uint32_t r = (color >> 16) & 0xFF;
  const uint32_t g = (color >> 8) & 0xFF;
  const uint32_t b = color & 0xFF;
  return (r * 299 + g * 587 + b * 114) / 1000 < 48;
}

}  // namespace espcontrol::waste
