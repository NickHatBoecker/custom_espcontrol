#pragma once

// Include after the open entities card helpers in button_grid.h.
#include "page_legacy_modal_port.h"

namespace espcontrol::pages {
struct PageLightsOnModalEnvironment {
  uint32_t accent_color{DEFAULT_ACCENT_COLOR};
  int width_compensation_percent{100};
  const lv_font_t* label_font{nullptr};
  const lv_font_t* icon_font{nullptr};
};
struct PageLightsOnModalFamily {
  using Context = LightsOnCardCtx;
  using Environment = PageLightsOnModalEnvironment;
  struct State {
    uint64_t revision{0};
    bool initialized{false};
  };
  static constexpr ControlModalKind kind = ControlModalKind::LIGHTS_ON;
  static constexpr const char* tag = "lights on panel setup";
  static LightsOnModalLifetime& lifetime() {
    return lights_on_modal_lifetime();
  }
  static bool matches(const PageStore& store, const CardDefinition& card) {
    return store.field(card, CardField::TYPE) == "lights_on";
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
    ctx.count = lights_on::parse_count(read(""));
    ctx.lights = std::string(lights_on::whole_lines(read("on_lights"), LIGHTS_ON_TEXT_MAX_LEN));
    ctx.available = ctx.count >= 0;
    state.revision = revision;
    state.initialized = true;
    // The open popup follows the data.
    lights_on_request_refresh(&ctx);
  }
  static bool can_open(Context* ctx, State&) {
    return lights_on_ready(ctx);
  }
  static void open(Context* ctx) {
    lights_on_open_modal(ctx);
  }
  static void hide() {
    lights_on_hide_modal();
  }
  static Context* active() {
    return lights_on_modal_ui().active;
  }
  static lv_obj_t* overlay() {
    return lights_on_modal_ui().overlay;
  }
  static std::string title(Context* ctx) {
    return lights_on_title(ctx);
  }
  static void cancel(Context*) {}
};
}  // namespace espcontrol::pages
