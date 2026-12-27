---
bookHidden: true
bookToC: false
---

# monster_human_assassin

[TWHL](https://twhl.info/wiki/page/monster_human_assassin)

### Skill variables

* **sk_hassassin_health** - monster's health.
* **sk_hassassin_cloaking** - whether the cloaking is enabled. By default it's set to 0 on easy and normal, and to 1 on hard difficulty (replicating the behavior from Half-Life).
* **sk_9mm_bullet** - handgun bullet damage.

### Default classification

`Human Military`, or `Blackops` if `blackops_classify` server feature is enabled.

### Default display name

`Female Assassin`

### Soundscripts

* **HAssassin.Shot** - silenced handgun shot.
* **HAssassin.Footstep** - footstep sound.
* **HAssassin.Cloak** - going invisible.
* **HAssassin.Pain** - pain sounds. Empty by default.
* **HAssassin.Die** - death sounds. Empty by default.
* **HAssassin.Use** - start following the ally player. By default it uses the `HA_OK` sentence group.
* **HAssassin.UnUse** - stop following the ally player. By default it uses the `HA_WAIT` sentence group.
* **HAssassin.FriendlyFireComplaint** - hit by ally player. Empty by default.

### Special activities

* `ACT_HOP` - default activity for [jumping start sequence]({{< ref "entity-templates/#jumping" >}}).

### Attacks

* *Melee Attack 1* - jump (not configurable).
* *Melee Attack 2* - kick attack. Enabled only if the sequence with `ACT_MELEE_ATTACK2` activity has events for [trace hull attacks]({{< ref "entity-templates/#trace_hull_attacks" >}}). If events are missing (which is the case in the default model) the melee attack won't be used. See [entity template examples](#entity-template-examples).
* *Range Attack 1* - pistol attack.
* *Range Attack 2* - throw grenade.

### Animation events

* `1` - fire a pistol. Play **HAssassin.Shot** soundscript.
* `2` - throw a timed grenade.
* `3` - jump.

### Entity template examples

{{% tabs %}}

{{% tab "Allow squad leaders" %}}
Allow female assassins to be squad leaders (in original Half-Life they can't).
```json
{
    "monster_human_assassin": {
        "squad_capability": {
            "can_recruit": true
        }
    }
}
```
{{% /tab %}}

{{% tab "Voice lines" %}}
Reusing Gina's voice lines from Decay for human assassin.
```json
{
    "monster_human_assassin": {
        "soundscripts": {
            "HAssassin.Pain": {
                "waves": ["gina/gina_pain0.wav", "gina/gina_pain1.wav", "gina/gina_pain2.wav", "gina/gina_pain3.wav"],
                "volume": 0.6,
                "pitch": 95
            },
            "HAssassin.Die": {
                "waves": ["gina/gina_die0.wav", "gina/gina_die1.wav", "gina/gina_die2.wav"],
                "volume": 0.6,
                "pitch": 95
            },
            "HAssassin.Use": {
                "waves": ["gina/gina_use0.wav", "gina/gina_use1.wav", "gina/gina_use2.wav", "gina/gina_use3.wav", "gina/gina_use4.wav", "gina/gina_use5.wav"],
                "volume": 0.6,
                "pitch": 95
            },
            "HAssassin.UnUse": {
                "waves": ["gina/gina_unuse0.wav", "gina/gina_unuse1.wav", "gina/gina_unuse2.wav", "gina/gina_unuse3.wav", "gina/gina_unuse4.wav"],
                "volume": 0.6,
                "pitch": 95
            }
        }
    }
}
```
{{% /tab %}}

{{% tab "Loot Drop rules" %}}
Custom [loop drop]({{< ref "entity-templates/#loot_drop" >}}) rules to make female assassin drop the handgun ammo and a single hand grenade on death.

```json
{
    "monster_human_assassin": {
        "loot_drop": [
            {
                "classname": "weapon_handgrenade",
                "ent_template": {
                    "supply": 1
                }
            },
            {
                "classname": "ammo_9mmclip"
            }
        ]
    }
}
```
{{% /tab %}}

{{% tab "Melee attacks" %}}
The default female assassin model in Half-Life has kick attack animations, but these are not used in the game and lack the animation events. Featureful SDK allows to enable melee attack for female assassin but it requires some setup.

First, edit the model:

* Change the activity of `kick` animation from `ACT_MELEE_ATTACK1` to `ACT_MELEE_ATTACK2`.
* `kickshort` is already `ACT_MELEE_ATTACK2`. You may edit the Activity Weight sequences if you want one of the sequences to have more chance to run than the other.
* Add animation events for [trace hull attacks]({{< ref "entity-templates/#trace_hull_attacks" >}}) on both `kick` and `kickshort` animations.
    - The events can be arbitrary positive numbers, just make sure they don't clash with existing [animation events](#animation-events).
    - The `kick` sequence includes two kicks, so add two events, e.g. event 5 on frame 5 and event 4 on frame 20.
    - The `kickshort` sequence has one kick: add one event, e.g. event 4 on frame 10.

Now, let's write the entity template for `monster_human_assassin`. In this example we use events 4 and 5, so we configure `"trace_hull_attacks"` for them:

```json
{
    "monster_human_assassin": {
        "check_melee_attack2": {
            "distance": 70
        },
        "trace_hull_attacks": {
            "4": {
                "distance": 80,
                "punchangle": {
                    "pitch": 5
                },
                "knock": {
                    "forward": 100,
                    "up": 75
                },
                "damage_info": {
                    "damage": 10,
                    "type": ["club"]
                },
                "hit_soundscript": {
                    "waves": ["zombie/claw_strike1.wav", "zombie/claw_strike2.wav", "zombie/claw_strike3.wav"],
                    "channel": "weapon"
                }
            },
            "5": {
                "distance": 80,
                "punchangle": {
                    "pitch": 5,
                    "roll": -18
                },
                "knock": {
                    "right": -100
                },
                "damage_info": {
                    "damage": 10,
                    "type": ["club"]
                },
                "hit_soundscript": {
                    "waves": ["zombie/claw_strike1.wav", "zombie/claw_strike2.wav", "zombie/claw_strike3.wav"],
                    "channel": "weapon"
                }
            }
        }
    }
}
```

{{% /tab %}}

{{% /tabs %}}
