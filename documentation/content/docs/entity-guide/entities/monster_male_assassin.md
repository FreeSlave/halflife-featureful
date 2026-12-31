---
bookHidden: true
bookToC: false
---

# ![](/images/opfor.png) monster_male_assassin

{{% hint warning %}}
The **massn.mdl** from Opposing Force lacks [head hitgroup]({{< ref hitgroups >}}) (so shooting the monster's head doesn't count as a headshot). This is not a code problem, but a model problem. Make sure the model hitgroups are set properly. The model distributed in the sample mod has its head hitgroup fixes.
{{% /hint %}}

### Changes

* When male assassin checks for friendly fire he takes into account all allies, not only those who are in the same squad as him.
* With the right set of animations the male assassins can kick/throw back grenades, just like [monster_human_grunt]({{< ref monster_human_grunt >}}) in PS2 version of Half-Life.

### Parameters

* See [monster_human_grunt]({{< ref "monster_human_grunt/#new-parameters" >}}).

### Skill variables

* **sk_massassin_health** - monster's health. If not defined, **sk_hgrunt_health** is used.
* **sk_massassin_kick** - kick damage. If not defined, **sk_hgrunt_kick** is used.
* **sk_massassin_gspeed** - the grenade speed when it's thrown. If not defined, **sk_hgrunt_gspeed** is used.
* **sk_762_bullet** - sniper rifle bullet damage. Default value is 35 on easy and medium, 40 on hard.

### Default classification

`Human Military`, or `Blackops` if `blackops_classify` server feature is enabled.

### Default display name

`Male Assassin`

### Soundscripts

* **Massn.Pain** - pain sounds. Empty by default.
* **Massn.Die** - death sounds. Empty by default.
* **Massn.Reload** - reload sound. Derived from **NPC.Reload**
* **Massn.9MM** - burst MP5 shot. Derived from **NPC.9MM**
* **Massn.GrenadeLaunch** - MP5 grenade launch. Derived from **NPC.GrenadeLaunch**
* **Massn.Sniper** - sniperrifle fire. Derived from **NPC.Sniper**
* **Massn.Use** - start following the ally player. Empty by default.
* **Massn.UnUse** - stop following the ally player. Empty by default.
* **Massn.FriendlyFireComplaint** - hit by ally player. Empty by default.

### Special activities

* Same as [monster_human_grunt]({{< ref monster_human_grunt >}})

### Attacks

Same as [monster_human_grunt]({{< ref "monster_human_grunt/#attacks" >}}).

### Animation events

Same as [monster_human_grunt]({{< ref "monster_human_grunt/#animation-events" >}}), but deals **sk_massassin_kick** damage on kick event.

### Bugfixes

* Opposing Force male assassin model didn't set proper hitgroups for hitboxes (which prevented taking the increased headshot damage). The sample mod has the hitgroups fixed. If you use custom models, make sure the proper hitgroups are set for hitboxes.

### Entity template examples

{{% tabs %}}

{{% tab "Equipment Drop rules" %}}
Default [equipment drop]({{< ref "entity-templates/#equipment_drop" >}}) rules plus the rule for hand grenade dropping.

```json
{
    "monster_male_assassin": {
        "equipment_drop": [
            {
                "weapons": 1,
                "classname": "weapon_9mmAR"
            },
            {
                "weapons": 8,
                "classname": "weapon_sniperrifle"
            },
            {
                "weapons": 4,
                "classname": "ammo_ARgrenades",
                "at_position": "body"
            },
            {
                "weapons": 2,
                "classname": "weapon_handgrenade",
                "ent_template": {
                    "supply": 1
                },
                "at_position": "body"
            }
        ]
    }
}
```
{{% /tab %}}

{{% /tabs %}}
