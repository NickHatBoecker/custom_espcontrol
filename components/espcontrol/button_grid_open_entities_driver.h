#pragma once

#include "lvgl_object_flags.h"

// Shared main-grid/subpage lifecycle. The grid releases tracked allocations
// before rebinding; OpenEntitiesCardCtx releases its subscriptions and popup.
template<typename T>
inline T *grid_track_runtime_allocation(lv_obj_t *owner, T *ptr);

namespace espcontrol::cards {
inline bool open_entities_driver_matches(const Context &context) {
  return context.runtime.driver == card_runtime::CardDriverId::OPEN_ENTITIES;
}

inline const char *open_entities_driver_icon(const std::string &name, const char *fallback) {
  return find_icon(name.empty() || name == "Auto" ? fallback : name.c_str());
}

inline bool open_entities_driver_setup_visual(
    BtnSlot &slot, const ParsedCfg &config, const Context &context) {
  if (!open_entities_driver_matches(context)) return false;
  lv_obj_set_user_data(slot.btn, nullptr);
  lv_label_set_display_text(slot.icon_lbl, open_entities_driver_icon(config.icon, "Door"));
  lv_label_set_display_text(slot.text_lbl, "--");
  espcontrol::lvgl_flags::set<LV_OBJ_FLAG_HIDDEN>(slot.sensor_container, false);
  lv_obj_align(slot.sensor_container, LV_ALIGN_TOP_RIGHT, 0, 0);
  lv_label_set_display_text(slot.sensor_lbl, "--");
  lv_label_set_display_text(slot.unit_lbl, "");
  apply_push_button_transition(slot.btn);
  return true;
}

inline bool open_entities_driver_bind_data(
    BtnSlot &slot, const ParsedCfg &config, const Context &context,
    const CardPalette &palette, const DisplayProfile &display) {
  if (!open_entities_driver_matches(context)) return false;
  lv_obj_set_user_data(slot.btn, nullptr);
  if (config.entity.compare(0, 7, "sensor.") != 0) return true;
  auto *ctx = grid_track_runtime_allocation(slot.btn, new OpenEntitiesCardCtx());
  ctx->entity_id = config.entity;
  ctx->label_other = config.label;
  ctx->label_one = config.unit;
  ctx->btn = slot.btn;
  ctx->icon_lbl = slot.icon_lbl;
  ctx->label_lbl = slot.text_lbl;
  ctx->count_lbl = slot.sensor_lbl;
  ctx->icon_closed = open_entities_driver_icon(config.icon, "Door");
  ctx->icon_open = open_entities_driver_icon(config.icon_on, "Door Open");
  ctx->label_font = lv_obj_get_style_text_font(slot.text_lbl, LV_PART_MAIN);
  ctx->icon_font = lv_obj_get_style_text_font(slot.icon_lbl, LV_PART_MAIN);
  ctx->width_compensation_percent = display_main_width_percent(display);
  ctx->accent_color = palette.has_on
    ? palette.on_val : display_correct_color(DEFAULT_ACCENT_COLOR, display);
  lv_obj_set_user_data(slot.btn, ctx);
  subscribe_open_entities_card(ctx);
  return true;
}

inline bool open_entities_driver_bind_subpage(
    BtnSlot &slot, const ParsedCfg &config, const Context &context,
    const CardPalette &palette, const DisplayProfile &display) {
  if (!open_entities_driver_bind_data(slot, config, context, palette, display)) return false;
  auto *ctx = static_cast<OpenEntitiesCardCtx *>(lv_obj_get_user_data(slot.btn));
  if (ctx) {
    bind_navigation_button_action(slot.btn, [](lv_event_t *event) {
      open_entities_open_modal(static_cast<OpenEntitiesCardCtx *>(lv_event_get_user_data(event)));
    }, ctx);
  }
  return true;
}

inline bool open_entities_driver_handle_main_click(
    const Context &context, const ParsedCfg &, lv_obj_t *button) {
  if (!open_entities_driver_matches(context)) return false;
  if (button)
    open_entities_open_modal(static_cast<OpenEntitiesCardCtx *>(lv_obj_get_user_data(button)));
  return true;
}

}  // namespace espcontrol::cards
