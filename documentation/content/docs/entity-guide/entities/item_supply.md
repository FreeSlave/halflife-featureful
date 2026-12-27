---
bookHidden: true
bookToC: false
entityCategory: pickup
---

# item_supply

An additional classname for an item that is meant to be configured via [entity templates]({{< ref "entity-templates" >}}) by the mod developer. It doesn't supply anything by default, but it can be changed via [supply property]({{< ref "entity-templates/#supply" >}}).

By default `item_supply` uses **models/w_weaponbox.mdl** as its model.

### Soundscripts

* **Item.Pickup** - the item is getting picked up.

### Entity template examples

{{% tabs %}}

{{% tab "Ammo" %}}
```json
{
    "item_supply": {
        "supply": {
            "ammo": {
                "buckshot": 8,
                "9mm": 25,
                "357": 6,
                "bolts": 4,
                "Hand Grenade": 1
            }
        }
    }
}
```
{{% /tab %}}

{{% /tabs %}}
