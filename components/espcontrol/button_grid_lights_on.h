#pragma once

#include "lights_on_modal_lifetime.h"
#include "lights_on_view.h"

// Internal implementation detail for button_grid.h. Include button_grid.h from device YAML.

// Card counting the lights that are on. A Home Assistant template sensor
// provides the count as its state, plus this attribute:
//   on_lights  one "entity_id|name" line per light that is on

constexpr int LIGHTS_ON_MAX_ROWS = 20;
constexpr size_t LIGHTS_ON_TEXT_MAX_LEN = 4096;
constexpr const char *LIGHTS_ON_OFF_SERVICE = "homeassistant.turn_off";
constexpr const char *LIGHTS_ON_OFF_GLYPH = "\U000F0425";  // mdi:power

struct LightsOnCardCtx {
  std::string entity_id;
  std::string lights;
  std::string label_one;
  std::string label_other;
  int count = -1;
  bool available = false;  // Required by the shared popup port.
  uint32_t accent_color = 0;
  int width_compensation_percent = 100;
  lv_obj_t *btn = nullptr;
  lv_obj_t *icon_lbl = nullptr;
  lv_obj_t *label_lbl = nullptr;
  lv_obj_t *count_lbl = nullptr;
  const char *icon_off = nullptr;
  const char *icon_on = nullptr;
  const lv_font_t *label_font = nullptr;
  const lv_font_t *icon_font = nullptr;
  void detach();
  ~LightsOnCardCtx() { detach(); }
};

struct LightsOnModalUi {
  lv_obj_t *overlay = nullptr;
  lv_obj_t *title_lbl = nullptr;
  lv_obj_t *list = nullptr;
  LightsOnCardCtx *active = nullptr;
  std::vector<std::string> row_entities;
  std::string rendered;  // Attribute text the rows were built from.
  lv_coord_t row_h = 0;
  bool refresh_pending = false;
};

inline LightsOnModalUi &lights_on_modal_ui() {
  static LightsOnModalUi ui;
  return ui;
}

inline void lights_on_refresh_modal(void *);

inline void lights_on_hide_modal() {
  LightsOnModalUi &ui = lights_on_modal_ui();
  LightsOnCardCtx *closing = ui.active;
  lv_obj_t *overlay = ui.overlay;
  if (ui.refresh_pending) lv_async_call_cancel(lights_on_refresh_modal, nullptr);
  ui = LightsOnModalUi();
  control_modal_delete_overlay(ControlModalKind::LIGHTS_ON, overlay);
  lights_on_modal_lifetime().notify_closed(closing);
}

inline void LightsOnCardCtx::detach() {
  ha_release_callbacks_for_owner(this);
  if (lights_on_modal_ui().active == this) lights_on_hide_modal();
  btn = nullptr;
  icon_lbl = nullptr;
  label_lbl = nullptr;
  count_lbl = nullptr;
}

inline const char *lights_on_translate(const char *key) { return espcontrol_i18n(key); }

inline bool lights_on_ready(const LightsOnCardCtx *ctx) {
  return ctx && ctx->count > 0 && !ctx->lights.empty();
}

// "3 On", also used as the popup title.
inline std::string lights_on_title(const LightsOnCardCtx *ctx) {
  if (!ctx || ctx->count < 0) return "--";
  const std::string_view caption = espcontrol::lights_on::caption(
    ctx->count, ctx->label_one, ctx->label_other, lights_on_translate);
  return std::to_string(ctx->count) + " " + std::string(caption);
}

inline void lights_on_apply_card(LightsOnCardCtx *ctx) {
  if (!ctx || !ctx->btn || !ctx->label_lbl) return;
  const std::string caption(espcontrol::lights_on::caption(
    ctx->count, ctx->label_one, ctx->label_other, lights_on_translate));
  lv_label_set_display_text(ctx->label_lbl, caption.c_str());
  if (ctx->count_lbl)
    lv_label_set_display_text(ctx->count_lbl,
      ctx->count < 0 ? "--" : std::to_string(ctx->count).c_str());
  if (ctx->icon_lbl)
    lv_label_set_display_text(ctx->icon_lbl, ctx->count > 0 ? ctx->icon_on : ctx->icon_off);
  set_card_checked_state(ctx->btn, ctx->count > 0);
}

// The long press on the card and the popup's "All off" button.
inline bool lights_on_turn_off_all(const LightsOnCardCtx *ctx) {
  if (!ctx) return false;
  return ha_send_entity_action(
    espcontrol::lights_on::entity_list(ctx->lights), LIGHTS_ON_OFF_SERVICE);
}

inline void lights_on_add_row(lv_obj_t *list, const std::string &name, bool switchable) {
  LightsOnModalUi &ui = lights_on_modal_ui();
  LightsOnCardCtx *ctx = ui.active;
  lv_obj_t *row = lv_obj_create(list);
  lv_obj_set_width(row, lv_pct(100));
  lv_obj_set_height(row, ui.row_h);
  lv_obj_set_style_radius(row, ui.row_h / 3, LV_PART_MAIN);
  lv_obj_set_style_bg_color(row,
    lv_color_hex(theme_display_color(current_theme().surface_primary)), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(row, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_border_width(row, 0, LV_PART_MAIN);
  lv_obj_set_style_shadow_width(row, 0, LV_PART_MAIN);
  lv_obj_set_style_pad_all(row, 0, LV_PART_MAIN);
  espcontrol::lvgl_flags::set<LV_OBJ_FLAG_SCROLLABLE>(row, false);
  espcontrol::lvgl_flags::set<LV_OBJ_FLAG_CLICKABLE>(row, false);

  // Only the button switches, so scrolling can never turn a light off.
  lv_obj_t *label = lv_label_create(row);
  lv_label_set_display_text(label, name.c_str());
  lv_label_set_long_mode(label, LV_LABEL_LONG_DOT);
  lv_obj_set_width(label, lv_obj_get_content_width(list) - ui.row_h - ui.row_h / 2);
  lv_obj_set_style_text_color(label, lv_color_hex(current_theme().text_primary), LV_PART_MAIN);
  if (ctx->label_font) lv_obj_set_style_text_font(label, ctx->label_font, LV_PART_MAIN);
  apply_text_width_compensation(label);
  lv_obj_align(label, LV_ALIGN_LEFT_MID, ui.row_h / 3, 0);

  if (!switchable) return;
  lv_obj_t *off = control_modal_create_round_button(
    row, ui.row_h, LIGHTS_ON_OFF_GLYPH, ctx->icon_font,
    ctx->accent_color, ctx->accent_color, ctx->width_compensation_percent);
  if (!off) return;
  control_modal_apply_readable_content_foreground(off, readable_text_color_for_bg(ctx->accent_color));
  lv_obj_align(off, LV_ALIGN_RIGHT_MID, 0, 0);
  lv_obj_add_event_cb(off, [](lv_event_t *event) {
    const auto index = static_cast<size_t>(reinterpret_cast<uintptr_t>(lv_event_get_user_data(event)));
    LightsOnModalUi &current = lights_on_modal_ui();
    if (index >= current.row_entities.size()) return;
    const std::string entity = current.row_entities[index];
    if (lights_on_modal_lifetime().action_allowed(current.active))
      ha_send_entity_action(entity, LIGHTS_ON_OFF_SERVICE);
  }, LV_EVENT_CLICKED, reinterpret_cast<void *>(static_cast<uintptr_t>(ui.row_entities.size() - 1)));
}

inline void lights_on_build_rows() {
  LightsOnModalUi &ui = lights_on_modal_ui();
  LightsOnCardCtx *ctx = ui.active;
  if (!ctx || !ui.list) return;
  const lv_coord_t scroll_y = lv_obj_get_scroll_y(ui.list);
  lv_obj_clean(ui.list);
  ui.row_entities.clear();
  ui.rendered = ctx->lights;
  lv_obj_update_layout(ui.list);
  std::string_view rest = ctx->lights;
  espcontrol::lights_on::Light light;
  int shown = 0;
  while (shown < LIGHTS_ON_MAX_ROWS && espcontrol::lights_on::next_light(rest, light)) {
    ui.row_entities.emplace_back(light.entity);
    lights_on_add_row(ui.list, std::string(light.name), true);
    ++shown;
  }
  const int hidden = ctx->count - shown;
  if (shown == LIGHTS_ON_MAX_ROWS && hidden > 0)
    lights_on_add_row(ui.list, "+" + std::to_string(hidden) + " " + espcontrol_i18n("more"), false);
  lv_obj_update_layout(ui.list);
  lv_obj_scroll_to_y(ui.list, scroll_y, LV_ANIM_OFF);
}

inline void lights_on_refresh_modal(void *) {
  LightsOnModalUi &ui = lights_on_modal_ui();
  ui.refresh_pending = false;
  LightsOnCardCtx *ctx = ui.active;
  if (!ctx) return;
  if (!lights_on_ready(ctx)) {
    lights_on_hide_modal();
    return;
  }
  const std::string title = lights_on_title(ctx);
  if (ui.title_lbl) lv_label_set_display_text(ui.title_lbl, title.c_str());
  set_clock_bar_modal_label(title);
  if (ui.rendered == ctx->lights) return;
  lights_on_build_rows();
  // New buttons need the same press guard as the ones created on opening.
  if (!lights_on_modal_lifetime().widgets_ready(ui.overlay)) lights_on_hide_modal();
}

// The open popup follows the data. It is rebuilt outside any event callback,
// because the change may arrive while one of its own buttons is dispatching.
inline void lights_on_request_refresh(LightsOnCardCtx *ctx) {
  LightsOnModalUi &ui = lights_on_modal_ui();
  if (ui.active != ctx || ui.refresh_pending) return;
  ui.refresh_pending = lv_async_call(lights_on_refresh_modal, nullptr) == LV_RESULT_OK;
}

inline void lights_on_open_modal(LightsOnCardCtx *ctx) {
  if (!lights_on_ready(ctx)) return;
  ControlModalShell shell = control_modal_open_shell(
    ControlModalKind::LIGHTS_ON, ctx->btn, ctx->width_compensation_percent,
    ctx->icon_font, lights_on_hide_modal);
  if (!shell.overlay || !shell.panel) return;
  LightsOnModalUi &ui = lights_on_modal_ui();
  ui.overlay = shell.overlay;
  ui.active = ctx;

  ControlModalLayout &layout = shell.layout;
  lv_coord_t gap = control_modal_scaled_px(12, layout.short_side);
  if (gap < 8) gap = 8;
  lv_coord_t row_h = control_modal_scaled_px(48, layout.short_side);
  if (row_h < 34) row_h = 34;
  ui.row_h = row_h;
  const lv_coord_t list_y = layout.inset + layout.back_size + gap;
  lv_coord_t list_h = layout.panel_h - list_y - layout.inset - row_h - gap;
  if (list_h < row_h) list_h = row_h;

  ui.title_lbl = control_modal_create_title(
    shell.panel, lights_on_title(ctx), shell.content_w - layout.back_size - gap,
    ctx->label_font, ctx->width_compensation_percent);
  lv_obj_align(ui.title_lbl, LV_ALIGN_TOP_MID, 0, layout.inset);

  ui.list = control_modal_create_scroll_list(shell.panel, shell.content_w, list_h, gap);
  lv_obj_align(ui.list, LV_ALIGN_TOP_LEFT, layout.inset, list_y);
  lights_on_build_rows();

  lv_obj_t *all_off = control_modal_create_text_button(
    shell.panel, espcontrol_i18n("All off"), shell.content_w, shell.content_w / 2,
    row_h, row_h / 2, ctx->accent_color, ctx->label_font);
  control_modal_apply_readable_content_foreground(all_off, readable_text_color_for_bg(ctx->accent_color));
  lv_obj_align(all_off, LV_ALIGN_BOTTOM_MID, 0, -layout.inset);
  lv_obj_add_event_cb(all_off, [](lv_event_t *) {
    LightsOnCardCtx *active = lights_on_modal_ui().active;
    if (lights_on_modal_lifetime().action_allowed(active)) lights_on_turn_off_all(active);
  }, LV_EVENT_CLICKED, nullptr);

  lv_obj_move_foreground(shell.overlay);
  if (!lights_on_modal_lifetime().widgets_ready(shell.overlay)) lights_on_hide_modal();
}

inline void lights_on_data_changed(LightsOnCardCtx *ctx) {
  lights_on_apply_card(ctx);
  lights_on_request_refresh(ctx);
}

inline void subscribe_lights_on_card(LightsOnCardCtx *ctx) {
  if (!ctx || ctx->entity_id.empty()) return;
  HaCallbackOwnerScope callback_owner(ctx);
  ha_subscribe_state(
    ctx->entity_id,
    std::function<void(esphome::StringRef)>([ctx](esphome::StringRef state) {
      const int count = espcontrol::lights_on::parse_count(string_ref_limited(state, 6));
      if (count == ctx->count) return;
      ctx->count = count;
      lights_on_data_changed(ctx);
    }), HA_SUBSCRIPTION_SCOPE_DEFAULT, true
  );
  ha_subscribe_attribute(
    ctx->entity_id, "on_lights",
    std::function<void(esphome::StringRef)>([ctx](esphome::StringRef value) {
      const std::string lights(espcontrol::lights_on::whole_lines(
        std::string_view(value.c_str(), value.size()), LIGHTS_ON_TEXT_MAX_LEN));
      if (lights == ctx->lights) return;
      ctx->lights = lights;
      lights_on_data_changed(ctx);
    }), HA_SUBSCRIPTION_SCOPE_DEFAULT, true
  );
}
