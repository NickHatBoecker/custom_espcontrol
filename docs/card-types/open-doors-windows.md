---
title: "Open Doors & Windows Cards"
description:
  How to count open doors, windows, and gates on your EspControl panel and list their names.
---

# Open Doors & Windows

An Open Doors & Windows card shows how many doors, windows, and gates are open. Tap it to see their names.

- The icon sits top left, the number top right, and your caption below.
- With something open, the card uses the active colour and the second icon.
- The popup lists up to 20 names, then **+N** more. It closes when the data changes.
- With nothing open, tapping does nothing.

## Home Assistant Template Sensor

The card reads one `sensor` entity. Its state is the number of open items, and the `open_names` attribute holds one name per line.

This example counts the members of a group called `binary_sensor.fenster_turen_tore`. Add it to `configuration.yaml` and use your own group:

```yaml
template:
  - sensor:
      - name: "Offene Fenster/Türen/Tore"
        unique_id: offene_fenster_tueren_tore
        icon: mdi:door-open
        state: >
          {{ expand('binary_sensor.fenster_turen_tore')
             | selectattr('state', 'eq', 'on')
             | list | count }}
        attributes:
          open_names: >
            {{ expand('binary_sensor.fenster_turen_tore')
               | selectattr('state', 'eq', 'on')
               | map(attribute='name')
               | join('\n') }}
```

Check the configuration under **Developer Tools → YAML**, then reload **Template Entities**.

## Setting Up the Card

1. Select a card and change its type to **Open Doors & Windows**.
2. Set **Open Items Sensor** to your template sensor.
3. Enter the two captions: one for exactly 1 open item, one for 0 or several. Empty captions show **Open** in the panel's language.
4. Choose the two icons: nothing open and something open.
5. Under **Custom Colours**, pick the **Active state colour** if you want your own.
6. Apply the configuration.

The card shows `--` while the sensor is unavailable.
