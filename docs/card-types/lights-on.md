---
title: "Lights On Cards"
description:
  How to count the lights that are on, list them, and turn them off from your EspControl panel.
---

# Lights On

A Lights On card shows how many lights are on. Tap it to see them, or hold it to turn them all off.

- The icon sits top left, the number top right, and your caption below.
- With a light on, the card uses the active colour and the second icon.
- **Hold the card for 3 seconds** to turn off every listed light. There is no confirmation.
- The popup has a power button next to each light and an **All off** button. It stays open until nothing is on.
- The popup shows up to 20 lights, then **+N** more. Turning all off includes those.
- With nothing on, tapping and holding do nothing.

## Home Assistant Template Sensor

The card reads one `sensor` entity. Its state is the number of lights that are on, and the `on_lights` attribute holds one `entity_id|name` line per light. The card turns off exactly the entities listed there.

This example counts every light that is on, except those labelled `ignore_in_espcontrol`. Add it to `configuration.yaml`:

```yaml
template:
  - sensor:
      - name: "Eingeschaltete Lichter"
        unique_id: eingeschaltete_lichter
        icon: mdi:lightbulb-group
        state: >
          {% set ignored = label_entities('ignore_in_espcontrol') %}
          {{ states.light
             | selectattr('state', 'eq', 'on')
             | rejectattr('entity_id', 'in', ignored)
             | list
             | count }}
        attributes:
          on_lights: >
            {% set ignored = label_entities('ignore_in_espcontrol') %}
            {% for light in states.light
               | selectattr('state', 'eq', 'on')
               | rejectattr('entity_id', 'in', ignored)
               | sort(attribute='name') %}
            {{- light.entity_id ~ '|' ~ light.name ~ '\n' }}
            {%- endfor %}
```

Light groups count like any other light. Label the members of a group if only the group should appear.

Check the configuration under **Developer Tools → YAML**, then reload **Template Entities**.

## Setting Up the Card

1. [Allow the panel to perform Home Assistant actions](/getting-started/home-assistant-actions). Without this, nothing turns off.
2. Select a card and change its type to **Lights On**.
3. Set **Lights On Sensor** to your template sensor.
4. Enter the two captions: one for exactly 1 light, one for 0 or several. Empty captions show **On** in the panel's language.
5. Choose the two icons: all off and something on.
6. Under **Custom Colours**, pick the **Active state colour** if you want your own.
7. Apply the configuration.

The card shows `--` while the sensor is unavailable.
