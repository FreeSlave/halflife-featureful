---
bookHidden: true
bookToC: false
entityCategory: object
---

# item_airtank

[TWHL](https://twhl.info/wiki/page/item_airtank)

### Changes

* Now `item_airtank` has settable model and health.
* `item_airtank` won't supply air to the player who doesn't need it (so the tank won't be drained for nothing).

### New parameters

* ![](/images/svencoop.png) `Target: On consume` - trigger when the tank is getting consumed by player. The activator is player.
* ![](/images/svencoop.png) `Target: On refill` - trigger when the tank is getting recharged. The activator is `item_airtank` itself.

### Skill variables

* `sk_airtank_refill_delay` - the time before the air tank is getting recharged. Default value is 30 seconds.

### Soundscripts

* **AirTank.Supply** - air is supplied to the player.
* **AirTank.Deny** - currently out of air and player is touching the airtank.
* **AirTank.Refill** - played when the air tank is recharged. Empty by default.

### Entity template examples

{{% tabs %}}

{{% tab "Supply" %}}
`item_airtank` supports [supply]({{< ref "entity-templates/#supply" >}}) entity template property, so it's possile to give something else besides air.

```json
{
    "item_airtank": {
        "supply": {
            "armor": 10,
            "air_time": 12
        }
    }
}
```
{{% /tab %}}

{{% tab "Indestructible" %}}
By default `item_airtank` has 20 hp and can be destroyed with any weapon. Use these [take_damage]({{< ref "entity-templates/#take_damage" >}}) rules to make it indestructible.
```json
{
    "item_airtank": {
        "take_damage": [
            {
                "modifier": {
                    "skip_damage": true
                }
            }
        ]
    }
}
```

{{% /tab %}}

{{% /tabs %}}
