---
bookHidden: true
bookToC: false
entityCategory: pickup
---

# item_vial

An additional classname for a configurable item. By default it's basically the same as [item_healthkit]({{< ref item_healthkit >}}) but provides 5 health points. Configure [supply]({{< ref "entity-templates/#supply" >}}) via entity templates.

### Soundscripts

* See [item_healthkit]({{< ref "item_battery/#soundscripts" >}}).

### Entity template examples

{{% tabs %}}

{{% tab "Health vial" %}}
```json
{
    "item_vial": {
        "own_visual": {
            "scale": 0.5
        },
        "size": "small_item",
        "pickup": {
            "hud_sprite": "item_healthkit"
        },
        "supply": {
            "health": [5, 5, 4],
            "allow_overheal": true
        },
        "soundscripts": {
            "HealhtKit.Pickup": {
                "volume": 0.6
            }
        }
    }
}
```
{{% /tab %}}

{{% /tabs %}}
