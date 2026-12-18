---
bookHidden: true
bookToC: false
entityCategory: pickup
---

# item_shard

An additional classname for a configurable item. By default it's basically the same as [item_battery]({{< ref item_battery >}}) but provides 5 armor points. Configure [supply]({{< ref "entity-templates/#supply" >}}) via entity templates.

### Soundscripts

* See [item_battery]({{< ref "item_battery/#soundscripts" >}}).

### Entity template examples

{{% tabs %}}

{{% tab "Armor shard" %}}
```json
{
    "item_shard": {
        "own_visual": {
            "scale": 0.5
        },
        "size": "small_item",
        "pickup": {
            "hud_sprite": "item_battery"
        },
        "supply": {
            "armor": [5, 5, 4],
            "allow_armor_overcharge": true
        },
        "soundscripts": {
            "Battery.Pickup": {
                "volume": 0.6
            }
        }
    }
}
```
{{% /tab %}}

{{% /tabs %}}
