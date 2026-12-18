---
bookHidden: true
bookToC: false
---

# ![](/images/opfor.png) monster_human_medic_ally

{{% hint info %}}
Despite the `ally` part in the entity name, the monster can be made enemy to the player via custom classification in the entity parameters or entity template.
{{% /hint %}}

### Changes

* Besides healing ally soldiers medics can also heal ally scientists and security guards.

### Skill variables

* **sk_medic_ally_health** - monster's health. If not defined, **sk_hgrunt_health** is used.
* **sk_medic_ally_kick** - kick damage. If not defined, **sk_hgrunt_kick** is used.
* **sk_medic_ally_gspeed** - the grenade speed when it's thrown. If not defined, **sk_hgrunt_ally_gspeed** is used.
* **sk_9mm_bullet** - handgun damage.
* **sk_357_bullet** - Desert Eagle bullet damage. Default value is 34.
* **sk_medic_ally_heal** - the amount of health charge.

### Default classification

`Player Ally Military`

### Default display name

`Medic Grunt`

### Soundscripts

* **MedicGrunt.Heal** - healing sound. Must be looped.
* **MedicGrunt.Pain** - pain sound. Derived from **HGruntAlly.Pain**
* **MedicGrunt.Die** - death sound. Derived from **HGruntAlly.Die**
* **MedicGrunt.CallMedic** - call another medic when low on health. Derived from **HGruntAlly.CallMedic**
* **MedicGrunt.Handgun** - handgun fire. Derived from **NPC.Handgun**
* **MedicGrunt.Reload** - handgun reload. Derived from **NPC.Reload**
* **MedicGrunt.DesertEagle** - Desert Eagle fire. Derived from **NPC.DesertEagle**
* **MedicGrunt.ReloadDesertEagle** - Desert Eagle reload. Derived from **NPC.ReloadDesertEagle**

### Special activities

* Same as [monster_human_grunt]({{< ref monster_human_grunt >}})
* `ACT_ARM` - draw a needle.
* `ACT_DISARM` - put the needle away.

### Entity template examples

{{% tabs %}}

{{% tab "Trace Attack rules" %}}
Uses same rules as [monster_human_grunt_ally]({{< ref monster_human_grunt_ally >}}).
{{% /tab %}}

{{% tab "Equipment Drop rules" %}}
Default [equipment drop]({{< ref "entity-templates/#equipment_drop" >}}) rules plus the rule for hand grenade dropping.

```json
{
    "monster_human_medic_ally": {
        "equipment_drop": [
            {
                "weapons": 1,
                "classname": "weapon_eagle"
            },
            {
                "weapons": 2,
                "classname": "weapon_9mmhandgun"
            },
            {
                "weapons": 8,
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
