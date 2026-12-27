#pragma once

// Include after the waste card helpers in button_grid.h.
#include "page_legacy_modal_port.h"

namespace espcontrol::pages {
struct PageWasteModalEnvironment {
  uint32_t accent_color{DEFAULT_ACCENT_COLOR};
  int width_compensation_percent{100};
  const lv_font_t* label_font{nullptr};
  const lv_font_t* icon_font{nullptr};
};
struct PageWasteModalFamily {
  using Context = WasteCardCtx;
  using Environment = PageWasteModalEnvironment;
  struct State {
    uint64_t revision{0};
    bool initialized{false};
  };
  static constexpr ControlModalKind kind = ControlModalKind::WASTE_COLLECTION;
  static constexpr const char* tag = "waste collection panel setup";
  static WasteModalLifetime& lifetime() {
    return waste_modal_lifetime();
  }
  static bool matches(const PageStore& store, const CardDefinition& card) {
    return store.field(card, CardField::TYPE) == "waste_collection";
  }
  static bool initialize_context(Context& ctx, const ParsedCfg& config, const Environment& env) {
    ctx.entity_id = config.entity;
    ctx.accent_color = env.accent_color;
    ctx.width_compensation_percent = env.width_compensation_percent;
    ctx.label_font = env.label_font;
    ctx.icon_font = env.icon_font;
    return true;
  }
  static void subscribe(Context*) {}
  static void pull(Context& ctx, PageEntityStateRuntime& graph, ConfigurationHandle card, State& state) {
    const auto revision = graph.revision();
    if (state.initialized && state.revision == revision) return;
    const auto read = [&](std::string_view attribute) {
      const auto value = graph.read_attribute(card, ctx.entity_id, attribute);
      return value.status == PageEntityStatus::AVAILABLE ? value.value : std::string_view{};
    };
    const auto date = read("").substr(0, 10);
    const std::string next_date(date);
    const std::string next_bins(read("bins").substr(0, WASTE_BINS_TEXT_MAX_LEN));
    const int next_days = waste::parse_days(read("days_until"));
    const bool changed = state.initialized &&
        (next_date != ctx.date || next_bins != ctx.bins || next_days != ctx.days_until);
    ctx.date = next_date;
    ctx.bins = next_bins;
    ctx.days_until = next_days;
    ctx.available = date.size() == 10 && !ha_entity_state_unavailable_ref(
        ctx.entity_id, esphome::StringRef(date.data(), date.size()));
    state.revision = revision;
    state.initialized = true;
    // The open popup is a snapshot, so close it when the data behind it changes.
    if (changed && active() == &ctx && !page_lvgl_dispatching() && !modal_callback_dispatching()) hide();
  }
  static bool can_open(Context* ctx, State&) {
    return waste_card_ready(ctx);
  }
  static void open(Context* ctx) {
    waste_open_modal(ctx);
  }
  static void hide() {
    waste_hide_modal();
  }
  static Context* active() {
    return waste_modal_ui().active;
  }
  static lv_obj_t* overlay() {
    return waste_modal_ui().overlay;
  }
  static std::string title(Context* ctx) {
    return waste_card_title(ctx);
  }
  static void cancel(Context*) {}
};
}  // namespace espcontrol::pages
