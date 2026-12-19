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

### Soundscripts

* **AirTank.Supply** - air is supplied to the player.
* **AirTank.Deny** - currently out of air and player is touching the airtank.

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

{{% /tabs %}}
