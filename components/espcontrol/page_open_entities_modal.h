#pragma once

// Include after the open entities card helpers in button_grid.h.
#include "page_legacy_modal_port.h"

namespace espcontrol::pages {
struct PageOpenEntitiesModalEnvironment {
  uint32_t accent_color{DEFAULT_ACCENT_COLOR};
  int width_compensation_percent{100};
  const lv_font_t* label_font{nullptr};
  const lv_font_t* icon_font{nullptr};
};
struct PageOpenEntitiesModalFamily {
  using Context = OpenEntitiesCardCtx;
  using Environment = PageOpenEntitiesModalEnvironment;
  struct State {
    uint64_t revision{0};
    bool initialized{false};
  };
  static constexpr ControlModalKind kind = ControlModalKind::OPEN_ENTITIES;
  static constexpr const char* tag = "open entities panel setup";
  static OpenEntitiesModalLifetime& lifetime() {
    return open_entities_modal_lifetime();
  }
  static bool matches(const PageStore& store, const CardDefinition& card) {
    return store.field(card, CardField::TYPE) == "open_entities";
  }
  static bool initialize_context(Context& ctx, const ParsedCfg& config, const Environment& env) {
    ctx.entity_id = config.entity;
    ctx.label_other = config.label;
    ctx.label_one = config.unit;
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
    const int next_count = open_entities::parse_count(read(""));
    const std::string next_names(read("open_names").substr(0, OPEN_ENTITIES_TEXT_MAX_LEN));
    const bool changed = state.initialized && (next_count != ctx.count || next_names != ctx.names);
    ctx.count = next_count;
    ctx.names = next_names;
    ctx.available = next_count >= 0;
    state.revision = revision;
    state.initialized = true;
    // The open popup is a snapshot, so close it when the data behind it changes.
    if (changed && active() == &ctx && !page_lvgl_dispatching() && !modal_callback_dispatching()) hide();
  }
  static bool can_open(Context* ctx, State&) {
    return open_entities_ready(ctx);
  }
  static void open(Context* ctx) {
    open_entities_open_modal(ctx);
  }
  static void hide() {
    open_entities_hide_modal();
  }
  static Context* active() {
    return open_entities_modal_ui().active;
  }
  static lv_obj_t* overlay() {
    return open_entities_modal_ui().overlay;
  }
  static std::string title(Context* ctx) {
    return open_entities_title(ctx);
  }
  static void cancel(Context*) {}
};
}  // namespace espcontrol::pages
