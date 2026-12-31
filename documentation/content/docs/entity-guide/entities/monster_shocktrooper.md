---
bookHidden: true
bookToC: false
---

# ![](/images/opfor.png) monster_shocktrooper

{{% hint warning %}}
The original shock trooper model from Opposing Force (**models/strooper.mdl**) has a bug with `limpingwalk` sequence (used by shock trooper when it's low on health) - the sequence doesn't have a looping flag, so the monster plays the sequence once and then just moves towards its goal without animation. The fixed model is distributed with the sample mod. Make sure your shock trooper model has a looping flag on the `limpingwalk` sequence.

The `frontkick` sequence on the original model references sounds by wrong paths (missing the **.wav** extension). This is fixed in the sample mod as well.
{{% /hint %}}

### Parameters

* See [monster_human_grunt]({{< ref "monster_human_grunt/#new-parameters" >}}).

### Skill variables

* **sk_shocktrooper_health** - monster's health. The number is multiplied by **sk_shocktrooper_health_factor** to get the actual health value.
* **sk_shocktrooper_health_factor** - the factor for **sk_shocktrooper_health**. This is 2.5 by default (the value from Opposing Force). This is applied only when the monster's health is set by the skill variable. The health value override in entity properties or in entity template doesn't get multiplied.
* **sk_shocktrooper_kick** - melee damage.
* **sk_shocktrooper_gspeed** - the spore speed when it's thrown.
* **sk_shocktrooper_maxcharge** - the shockrifle clip size. If set to 0, the clip size is infinite.
* **sk_shocktrooper_rchgspeed** - the time in seconds between recharging one point of shock ammo.
* [shock_beam skill variables]({{< ref "shock_beam/#skill-variables" >}}).

### Default classification

`Race X Shock`

### Default gib model

**models/strooper_gibs.mdl**

### Default display name

`Shock Trooper`

### Soundscripts

* **ShockTrooper.Pain** - pain sounds.
* **ShockTrooper.Die** - death sounds.
* **ShockTrooper.Fire** - firing a shock beam projectile.
* **ShockTrooper.Use** - start following the ally player. By default it uses the `ST_IDLE` sentence group.
* **ShockTrooper.UnUse** - stop following the ally player. By default it uses the `ST_ALERT` sentence group.
* **ShockTrooper.FriendlyFireComplaint** - hit by ally player. Empty by default.
* [shock_beam soundscripts]({{< ref "shock_beam/#soundscripts" >}}).
* [spore soundscripts]({{< ref "spore/#soundscripts" >}}).

### Visuals

* **ShockTrooper.MuzzleFlash** - temporary flash sprite played when firing a shock projectile.
* [shock_beam visuals]({{< ref "shock_beam/#visuals" >}}).
* [spore visuals]({{< ref "spore/#visuals" >}}).

