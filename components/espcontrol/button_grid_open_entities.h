#pragma once

#include "open_entities_modal_lifetime.h"
#include "open_entities_view.h"

// Internal implementation detail for button_grid.h. Include button_grid.h from device YAML.

// Read-only card counting open doors, windows and gates. A Home Assistant
// template sensor provides the count as its state, plus this attribute:
//   open_names  one open item name per line

constexpr int OPEN_ENTITIES_MAX_ROWS = 20;
constexpr size_t OPEN_ENTITIES_TEXT_MAX_LEN = 2048;

struct OpenEntitiesCardCtx {
  std::string entity_id;
  std::string names;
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
  const char *icon_closed = nullptr;
  const char *icon_open = nullptr;
  const lv_font_t *label_font = nullptr;
  const lv_font_t *icon_font = nullptr;
  void detach();
  ~OpenEntitiesCardCtx() { detach(); }
};

struct OpenEntitiesModalUi {
  lv_obj_t *overlay = nullptr;
  OpenEntitiesCardCtx *active = nullptr;
};

inline OpenEntitiesModalUi &open_entities_modal_ui() {
  static OpenEntitiesModalUi ui;
  return ui;
}

inline void open_entities_hide_modal() {
  OpenEntitiesModalUi &ui = open_entities_modal_ui();
  OpenEntitiesCardCtx *closing = ui.active;
  lv_obj_t *overlay = ui.overlay;
  ui = OpenEntitiesModalUi();
  control_modal_delete_overlay(ControlModalKind::OPEN_ENTITIES, overlay);
  open_entities_modal_lifetime().notify_closed(closing);
}

inline void OpenEntitiesCardCtx::detach() {
  ha_release_callbacks_for_owner(this);
  if (open_entities_modal_ui().active == this) open_entities_hide_modal();
  btn = nullptr;
  icon_lbl = nullptr;
  label_lbl = nullptr;
  count_lbl = nullptr;
}

inline const char *open_entities_translate(const char *key) { return espcontrol_i18n(key); }

inline bool open_entities_ready(const OpenEntitiesCardCtx *ctx) {
  return ctx && ctx->count > 0 && !ctx->names.empty();
}

// "3 Open", also used as the popup title.
inline std::string open_entities_title(const OpenEntitiesCardCtx *ctx) {
  if (!ctx || ctx->count < 0) return "--";
  const std::string_view caption = espcontrol::open_entities::caption(
    ctx->count, ctx->label_one, ctx->label_other, open_entities_translate);
  return std::to_string(ctx->count) + " " + std::string(caption);
}

inline void open_entities_apply_card(OpenEntitiesCardCtx *ctx) {
  if (!ctx || !ctx->btn || !ctx->label_lbl) return;
  const std::string caption(espcontrol::open_entities::caption(
    ctx->count, ctx->label_one, ctx->label_other, open_entities_translate));
  lv_label_set_display_text(ctx->label_lbl, caption.c_str());
  if (ctx->count_lbl)
    lv_label_set_display_text(ctx->count_lbl,
      ctx->count < 0 ? "--" : std::to_string(ctx->count).c_str());
  if (ctx->icon_lbl)
    lv_label_set_display_text(ctx->icon_lbl, ctx->count > 0 ? ctx->icon_open : ctx->icon_closed);
  set_card_checked_state(ctx->btn, ctx->count > 0);
}

inline std::vector<std::string> open_entities_split_names(const std::string &text) {
  std::vector<std::string> names;
  size_t start = 0;
  while (start < text.size() && static_cast<int>(names.size()) < OPEN_ENTITIES_MAX_ROWS) {
    size_t end = text.find('\n', start);
    if (end == std::string::npos) end = text.size();
    if (end > start) names.push_back(text.substr(start, end - start));
    start = end + 1;
  }
  return names;
}

inline void open_entities_open_modal(OpenEntitiesCardCtx *ctx) {
  if (!open_entities_ready(ctx)) return;
  ControlModalShell shell = control_modal_open_shell(
    ControlModalKind::OPEN_ENTITIES, ctx->btn, ctx->width_compensation_percent,
    ctx->icon_font, open_entities_hide_modal);
  if (!shell.overlay || !shell.panel) return;
  OpenEntitiesModalUi &ui = open_entities_modal_ui();
  ui.overlay = shell.overlay;
  ui.active = ctx;

  ControlModalLayout &layout = shell.layout;
  lv_coord_t gap = control_modal_scaled_px(12, layout.short_side);
  if (gap < 8) gap = 8;
  lv_coord_t row_h = control_modal_scaled_px(48, layout.short_side);
  if (row_h < 34) row_h = 34;
  const lv_coord_t list_y = layout.inset + layout.back_size + gap;
  lv_coord_t list_h = layout.panel_h - list_y - layout.inset;
  if (list_h < row_h) list_h = row_h;

  lv_obj_t *title_lbl = control_modal_create_title(
    shell.panel, open_entities_title(ctx), shell.content_w - layout.back_size - gap,
    ctx->label_font, ctx->width_compensation_percent);
  lv_obj_align(title_lbl, LV_ALIGN_TOP_MID, 0, layout.inset);

  lv_obj_t *list = control_modal_create_scroll_list(shell.panel, shell.content_w, list_h, gap);
  lv_obj_align(list, LV_ALIGN_TOP_LEFT, layout.inset, list_y);
  const uint32_t row_color = theme_display_color(current_theme().surface_primary);
  std::vector<std::string> rows = open_entities_split_names(ctx->names);
  const int hidden = ctx->count - static_cast<int>(rows.size());
  if (static_cast<int>(rows.size()) == OPEN_ENTITIES_MAX_ROWS && hidden > 0)
    rows.push_back("+" + std::to_string(hidden) + " " + espcontrol_i18n("more"));
  for (const std::string &name : rows) {
    lv_obj_t *row = control_modal_create_list_row(
      list, name, false, row_h, row_h / 3, ctx->accent_color, row_color,
      ctx->label_font, ctx->width_compensation_percent);
    if (row) espcontrol::lvgl_flags::set<LV_OBJ_FLAG_CLICKABLE>(row, false);
  }
  lv_obj_move_foreground(shell.overlay);
  if (!open_entities_modal_lifetime().widgets_ready(shell.overlay)) open_entities_hide_modal();
}

// The open popup is a snapshot, so close it when the data behind it changes.
inline void open_entities_data_changed(OpenEntitiesCardCtx *ctx) {
  if (open_entities_modal_ui().active == ctx) open_entities_hide_modal();
  open_entities_apply_card(ctx);
}

inline void subscribe_open_entities_card(OpenEntitiesCardCtx *ctx) {
  if (!ctx || ctx->entity_id.empty()) return;
  HaCallbackOwnerScope callback_owner(ctx);
  ha_subscribe_state(
    ctx->entity_id,
    std::function<void(esphome::StringRef)>([ctx](esphome::StringRef state) {
      const int count = espcontrol::open_entities::parse_count(string_ref_limited(state, 6));
      if (count == ctx->count) return;
      ctx->count = count;
      open_entities_data_changed(ctx);
    }), HA_SUBSCRIPTION_SCOPE_DEFAULT, true
  );
  ha_subscribe_attribute(
    ctx->entity_id, "open_names",
    std::function<void(esphome::StringRef)>([ctx](esphome::StringRef value) {
      const std::string names = string_ref_limited(value, OPEN_ENTITIES_TEXT_MAX_LEN);
      if (names == ctx->names) return;
      ctx->names = names;
      open_entities_data_changed(ctx);
    }), HA_SUBSCRIPTION_SCOPE_DEFAULT, true
  );
}
