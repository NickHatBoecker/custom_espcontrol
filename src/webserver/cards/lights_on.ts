import type { CardRegistry, CardUiServices } from "../application/card_registry";
import { escHtml, iconSlug } from "../application/ui_primitives";
import {
  cardContractAllowInSubpage,
  cardContractCardLabel,
  cardContractDefaultConfig,
  cardContractDomains,
} from "../generated/card_contract";

// Counts the lights that are on, from a Home Assistant template sensor.
// label: caption for zero or several lights, unit: caption for exactly one.

export function registerLightsOnCardTypes(registry: CardRegistry, cardUi: CardUiServices): void {
  registry.register("lights_on", {
    label: () => cardContractCardLabel("lights_on"),
    allowInSubpage: () => cardContractAllowInSubpage("lights_on"),
    hideLabel: true,
    cardMetadata: { preview: { badge: "lightbulb-group" } },
    defaultConfig: () => cardContractDefaultConfig("lights_on"),
    onSelect: function (b) {
      const defaults: any = cardContractDefaultConfig("lights_on");
      Object.keys(defaults).forEach(function (key) { (b as any)[key] = defaults[key]; });
    },
    renderSettings: function (panel, b, _slot, helpers) {
      const entity = helpers.renderCardEntityField(panel, b, helpers, {
        entity: {
          label: "Lights On Sensor",
          idSuffix: "entity",
          placeholder: "e.g. sensor.lights_on",
          domains: cardContractDomains("lights_on"),
          requiredMessage: "Add the lights on sensor before saving.",
        },
      });
      helpers.requireEntityDomain(entity.input, ["sensor"], "Choose a sensor entity (sensor.*).");

      helpers.renderCardTextField(panel, b, helpers, {
        field: "unit",
        idSuffix: "label-one",
        label: "Label (exactly 1 on)",
        placeholder: "On",
        rerender: true,
      });
      helpers.renderCardTextField(panel, b, helpers, {
        field: "label",
        idSuffix: "label",
        label: "Label (0 or several on)",
        placeholder: "On",
        rerender: true,
      });
      helpers.renderCardIconPair(panel, b, helpers, {
        pickerIdSuffix: "off-icon-picker",
        idSuffix: "icon",
        field: "icon",
        label: "Icon (all off)",
        fallback: () => "Lightbulb Off",
      }, {
        pickerIdSuffix: "on-icon-picker",
        idSuffix: "icon-on",
        field: "icon_on",
        label: "Icon (something on)",
        fallback: () => "Lightbulb Group",
      });
    },
    renderPreview: function (b) {
      const icon = b.icon_on && b.icon_on !== "Auto" ? iconSlug(b.icon_on) : "lightbulb-group";
      return {
        iconHtml: '<span class="sp-btn-icon mdi mdi-' + icon + '"></span>' +
          '<span class="sp-sensor-preview" style="position:absolute;top:var(--sp-card-padding, 8px);right:var(--sp-card-padding, 8px)">' +
          '<span class="sp-sensor-value">3</span></span>',
        labelHtml: '<span class="sp-btn-label">' + escHtml(b.label || "On") + '</span>',
        labelEditable: false,
      };
    },
  });
}
