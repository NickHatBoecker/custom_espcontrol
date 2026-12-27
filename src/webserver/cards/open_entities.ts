import type { CardRegistry, CardUiServices } from "../application/card_registry";
import { escHtml, iconSlug } from "../application/ui_primitives";
import {
  cardContractAllowInSubpage,
  cardContractCardLabel,
  cardContractDefaultConfig,
  cardContractDomains,
} from "../generated/card_contract";

// Counts open doors, windows, and gates from a Home Assistant template sensor.
// label: caption for zero or several open items, unit: caption for exactly one.

export function registerOpenEntitiesCardTypes(registry: CardRegistry, cardUi: CardUiServices): void {
  registry.register("open_entities", {
    label: () => cardContractCardLabel("open_entities"),
    allowInSubpage: () => cardContractAllowInSubpage("open_entities"),
    hideLabel: true,
    cardMetadata: { preview: { badge: "door-open" } },
    defaultConfig: () => cardContractDefaultConfig("open_entities"),
    onSelect: function (b) {
      const defaults: any = cardContractDefaultConfig("open_entities");
      Object.keys(defaults).forEach(function (key) { (b as any)[key] = defaults[key]; });
    },
    renderSettings: function (panel, b, _slot, helpers) {
      const entity = helpers.renderCardEntityField(panel, b, helpers, {
        entity: {
          label: "Open Items Sensor",
          idSuffix: "entity",
          placeholder: "e.g. sensor.open_doors_windows",
          domains: cardContractDomains("open_entities"),
          requiredMessage: "Add the open items sensor before saving.",
        },
      });
      helpers.requireEntityDomain(entity.input, ["sensor"], "Choose a sensor entity (sensor.*).");

      helpers.renderCardTextField(panel, b, helpers, {
        field: "unit",
        idSuffix: "label-one",
        label: "Label (exactly 1 open)",
        placeholder: "Open",
        rerender: true,
      });
      helpers.renderCardTextField(panel, b, helpers, {
        field: "label",
        idSuffix: "label",
        label: "Label (0 or several open)",
        placeholder: "Open",
        rerender: true,
      });
      helpers.renderCardIconPair(panel, b, helpers, {
        pickerIdSuffix: "closed-icon-picker",
        idSuffix: "icon",
        field: "icon",
        label: "Icon (nothing open)",
        fallback: () => "Door",
      }, {
        pickerIdSuffix: "open-icon-picker",
        idSuffix: "icon-on",
        field: "icon_on",
        label: "Icon (something open)",
        fallback: () => "Door Open",
      });
    },
    renderPreview: function (b) {
      const icon = b.icon_on && b.icon_on !== "Auto" ? iconSlug(b.icon_on) : "door-open";
      return {
        iconHtml: '<span class="sp-btn-icon mdi mdi-' + icon + '"></span>' +
          '<span class="sp-sensor-preview" style="position:absolute;top:var(--sp-card-padding, 8px);right:var(--sp-card-padding, 8px)">' +
          '<span class="sp-sensor-value">3</span></span>',
        labelHtml: '<span class="sp-btn-label">' + escHtml(b.label || "Open") + '</span>',
        labelEditable: false,
      };
    },
  });
}
