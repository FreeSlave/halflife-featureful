---
bookHidden: true
bookToC: false
entityCategory: object
---

# xen_plantlight

[TWHL](https://twhl.info/wiki/page/xen_plantlight)

{{% hint info %}}
This entity can play sound [animation events]({{< ref model-animation-events >}}). Use entity template with [autoprecache_sounds]({{< ref "entity-templates/#autoprecache_sounds" >}}) enabled to precache such sounds.
{{% /hint %}}

### New parameters

* `Custom model`

### New spawnflags

* ![](/images/svencoop.png) `Drop to Floor`.
* `Go across changelevel` - allow xen plant travel across level transition.
* `Ignore Player` - don't hide when player is near.

### Visuals

* **XenLight.Glow** - the glow sprite.

### Special activities

* `ACT_CROUCH` - retract/hide.
* `ACT_CROUCHIDLE` - stay retracted/hidden.
* `ACT_STAND` - deploy after being hidden.
