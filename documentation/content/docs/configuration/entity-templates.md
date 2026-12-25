---
title: "Entity templates"
toc_start_level: 1
---

# {{% param "title" %}}

Entity templates allow to define custom defaults applied to some entities (currently mostly monsters).

Consider that you want to use a second variation of a bullsquid throughout the mod, e.g. the one with a custom model, red blood, increased health and custom relationship classification. As a mapper you could set these parameters directly for each instance of the monster. But copying the chosen parameters each time you want to place such monster becomes tedious quickly. It's also prone to errors: consider the situation when you set the model, blood and health, but forgot to set classification. To make it even worse, if during the development you decide to change, for example, the health value for this kind of bullsquids, you would need to go through all your maps, find these bullsquids and set the new health value. Unacceptable!

This is where Entity templates come to the rescue. You define the template with custom parameters once and set the template name in the monster's properties (or you define the template for a monster class and it's applied to monsters of this classname automatically). Now instead of keeping an eye on the 4 parameters (in the example with bullsquid) you can stick to one (the template name). Moreover, the Entity templates allow to configure the [visuals]({{< ref visuals >}}) and [soundscripts]({{< ref soundscripts >}}) of the monster.

The Entity templates are configured via **templates/entities.json**. Each template has a name that is used by entities to refer to the template.

{{% hint info %}}
Entity templates can become hard to maintain when they grow in size and count. Ensure you studied the [JSON]({{< ref json >}}) format and use the proper software to view and edit **.json** files.
{{% /hint %}}

{{% hint warning %}}
When editing the entity templates ensure to run the mod in the developer mod to see the errors on the screen and allow re-parsing the configuration on the save-reload or the map restart. See [Recommendations]({{< ref "developing-the-mod/#recommendations" >}}).
{{% /hint %}}

## Examples

Here's a list of some useful example to give you the idea of what templates are capable of.

{{% details title="Example 1: Custom bullsquids" %}}
\
Let's say you want to add two new bullsquid variations: the yellow bullsquid from Half-Life Alpha and the crocodile-like green bullsquid from earlier stages of Half-Life 2 development. You made fine models for both bullsquids and grabbed custom sounds for the crocodile-like one. You also want to use the old spit model instead of a sprite as a projectile visual for the yellow bullsquid.

Create a **templates/entities.json** with the following contents:

```json
{
    "yellowbullsquid": {
        "own_visual": {
            "model": "models/yellowbullsquid.mdl"
        },
        "visuals": {
            "Bullsquid.Spit": {
                "model": "models/spit.mdl",
                "rendermode": "normal",
                "framerate": 1.0,
                "scale": 1
            }
        }
    },
    "crocsquid": {
        "own_visual": {
            "model": "models/crocsquid.mdl"
        },
        "soundscripts": {
            "Bullsquid.Attack": {
                "waves": ["bullsquid_hl2/attack2.wav", "bullsquid_hl2/attack3.wav"]
            },
            "Bullsquid.Growl": {
                "waves": ["bullsquid_hl2/attackgrowl1.wav", "bullsquid_hl2/attackgrowl2.wav", "bullsquid_hl2/attackgrowl3.wav"]
            }
        }
    }
}
```

Here, we created two templates called `yellowbullsquid` and `crocsquid`. Each defines the custom model (the `own_model` property). The yellow bullsquid defines a custom visual for its spit projectile. The crocodile-like bullsquid defines the custom soundscripts for spit attack and bite attack sounds.

Now, in the level editor all you have to do is to put some `monster_bullchicken` and set the desired template name in the `Entity Template` parameter (either `yellowbullsquid` or `crocsquid`). In the game these bullsquids will have the custom properties read from the template. Note that you still have access to the standard Half-Life bullsquid on your maps - just leave the `Entity Template` blank.

{{% /details %}}

{{% details title="Example 2: Female NPC" %}}
\
Let's say you want to add a female civilian NPC. You could base it on [monster_civilian]({{< ref monster_civilian >}}) or [monster_scientist]({{< ref monster_scientist >}}), with custom model, sounds and speech prefix.

```json
{
    "female_civ": {
        "own_visual": {
            "model": "models/us_gal.mdl"
        },
        "soundscripts": {
            "Civilian.Pain": {
                "waves": ["colette/colette_pain0.wav", "colette/colette_pain1.wav", "colette/colette_pain2.wav", "colette/colette_pain3.wav"]
            },
            "Civilian.Die": {
                "waves": ["colette/colette_die0.wav", "colette/colette_die1.wav", "colette/colette_die2.wav"]
            }
        },
        "speech_prefix": "FEM"
    }
}
```

{{% /details %}}

{{% details title="Example 3: Friendly Vortigaunt" %}}
\
Let's say your want a friendly vortigaunt variation in the mod, with a different model and beam effects. The default classification for the template can be changed via `classify` parameter:

```json
{
    "vort_friendly": {
        "own_visual": {
            "model": "models/islavef.mdl"
        },
        "classify": "Player Ally",
        "visuals": {
            "Vortigaunt.ZapBeamColor": {
                "color": [255, 96, 180]
            },
            "Vortigaunt.ArmBeamColor": {
                "color": [128, 16, 96]
            }
        },
        "skill": {
            "islave_health": 50,
            "islave_dmg_claw": 10,
            "islave_dmg_zap": 12,
            "islave_zap_rate": 1.25,
            "islave_revival": 1
        }
    }
}
```

We also set skill values the way so friendly vortigaunts have the same stats across all difficulties.

{{% /details %}}

{{% details title="Example 4: Modified default for a classname" %}}
\
If you give the template the same name as a monster's classname (e.g. `monster_scientist`), this template will be applied automatically to all instances of this class (unless the instance specifically refers to another template).

Let's assume you want to change the scale of the gibs for [monster_babycrab]({{< ref monster_babycrab >}}) and its default appearance - e.g. remove the default translucency (if you never noticed before - babycrabs in Half-Life are not fully opaque). You need to define the `"monster_babycrab"` template:

```json
{
    "monster_babycrab": {
        "own_visual": {
            "rendermode": "normal"
        },
        "gib_visual": {
            "scale": 0.5
        }
    },
}
```

Now all babycrabs will use this template (unless the different template is set in the babycrab's properties).

{{% /details %}}

# Format of entities.json

The document is an object where each property presents a named entity template. Template names technically can be any string, but it's better to stick to some strict set of characters, like latin letters, digits and underscore symbol, to avoid potential problems with compilers, level editors and bsp.

{{% hint warning %}}
It's better to avoid names starting with `monster_` unless you create a default template for the existing monster class. Consider that you called a template `monster_bodyguard` and use it on some security guards in your mod. Then, at some point Featureful SDK gets updated and introduces a new monster called `monster_bodyguard`. The template you previously defined now automatically gets applied to the new monster class even though it wasn't your original intention.
{{% /hint %}}

## Properties

Each template entry in the document may have the following properties:

### inherits

See [inheriting templates](#inheriting-templates).

### own_visual

The [visual]({{< ref visuals >}}) definition or the name of the visual from the *templates/visuals.json* for the entity's own model. This allows to change the default model of the entities belonging to the template, the model scale or, for example, make the entity semi-transparent.

This works with most entities that set a studio model for themselves: monsters, items, projectiles, Xen plants, PS2 rechargers, [item_eyescanner]({{< ref item_eyescanner >}}), [item_generic]({{< ref item_generic >}}), [env_model]({{< ref env_model >}}), [env_modeltrain]({{< ref env_modeltrain >}}) and also [env_spritetrain]({{< ref env_spritetrain >}}).

```json
{
    "template_name": {
        "own_visual": {
            "model": "models/custom_model.mdl",
            "rendermode": "additive",
            "alpha": 100,
            "scale": 1.5
        }
    }
}
```

### gib_visual

The [visual]({{< ref visuals >}}) definition or the name of the visual from the *templates/visuals.json* for the monster's gibs. This allows to change the default model or other render properties of the monster's gibs.

```json
{
    "template_name": {
        "gib_visual": {
            "scale": 0.5,
            "rendermode": "texture",
            "alpha": 192
        }
    },
}
```

### gib_disposition

An array of gib dispositions - allows to specify how many of which submodels should spawn and even allows spawning gibs of different models. Without a disposition defined the gib submodel is selected randomly, unless it's a **models/hgibs.mdl** - then the default gib disposition for human gibs is used (one skull at maximum; submodels for the rest of the gibs are selected in range `[1, 6]`).

{{% hint warning %}}
Setting a `Custom gib model` parameter on the entity instance completely disables gib disposition. Setting a custom model via `"gib_visual"` entity property doesn't affect the disposition.
{{% /hint %}}

Each array item can have the following properties:

* `"count"` - the number of gibs to spawn. Non-negative integer or range. Default value is 1.
* `"visual"` - the custom visual to apply to the gib. This allows to set a model different from the main monster gib model, or to set custom render parameters. The omitted properties are taken from the monster's `"gib_visual"` and default gib model for the monster.
* `"min_body"` - minimum gib submodel. The default value is 0.
* `"max_body"` - maximum gib submodel. If not set, it depends on the number of submodels in the model. The submodel will be randomized in range `[min_body, max_body]` for each spawned gib in this disposition.
* `"body"` - an alternative to `"min_body"` and `"max_body"`. Just one integer number to define the required submodel.
* `"position"` - where to spawn gibs. Possible values:
    - `"box"` - somewhere in the monster's bounding volume. This is the default.
    - `"head"` - at the eye position. Used by a human skull.
* `"fly_away"` - how the gibs should move after spawn. Possible values:
    - `"directed"` - depends on the attack direction. This is the default.
    - `"random"` - randomized direction. Used by a human skull.
* `"throw_at_player_chance"` - the chance of throwing the gib at the player's face (presumably for a spooky effect). This is used by a human skull. Default value is 0.0 (no chance). If the chance is passed, the `"fly_away"` property is ignored.
* `"blood"` - the blood color (see [blood](#blood) for possible color values). The decals drawn when gib touches the world geometry depend on the blood color. If omitted, the gib blood color will depend on the monster's blood color.

```json
{
    "monster_zombie": {
        "gib_disposition": [
            {
                "count": 1,
                "visual": {
                    "model": "models/hgibs.mdl"
                },
                "body": 0,
                "position": "head",
                "fly_away": "random",
                "throw_at_player_chance": 0.05,
                "blood": "red"
            },
            {
                "count": 2
            },
            {
                "count": 2,
                "visual": {
                    "model": "models/hgibs.mdl"
                },
                "min_body": 1,
                "max_body": 6,
                "blood": "red"
            }
        ]
    },
    "human_gibs_no_skull": {
        "gib_disposition": [
            {
                "count": 4,
                "visual": {
                    "model": "models/hgibs.mdl",
                },
                "min_body": 1,
                "max_body": 6,
                "blood": "red"
            }
        ]
    },
    "monster_alien_slave": {
        "gib_disposition": [
            {
                "count": 4,
            },
            {
                "count": 1,
                "visual": {
                    "model": "models/islave_gibs1.mdl"
                }
            }
        ]
    }
}
```

In this example we make `monster_zombie` to spawn the human skull on gibbing (with same parameters as default skull), along with 2 default gibs for the monster and 2 more human non-skull gibs (i.e. 5 gibs in total).

We also define the `"human_gibs_no_skull"` entity template that define the gib disposition for human gibs without a human skull. This is useful if you want to reuse the **models/hgibs.mdl** for the creatures without a human head (dogs, bears, etc.).

### classify

Default relationship classification for the monsters belonging to this template. Possible values:

* `"None"` - ignored by everyone and ignore everyone.
* `"Machine"` - aggressive against players and aliens. Used by turrets and robots.
* `"Human Passive"` - player ally who's afraid of enemies. Scientists and other civilians.
* `"Human Military"` - enemy human grunts.
* `"Alien Military"` - alien slaves, alien grunts and alien controllers.
* `"Alien Passive"` - ignore everyone, but get attacked by humans.
* `"Alien Monster"` - houndeyes, ichtyosaurus, zombies.
* `"Alien Prey"` - headcrabs.
* `"Alien Predator"` - bullsquids. Attack each other and hunt alien preys.
* `"Player Ally"` - ally security guards and monsters who are enemies by default but set to have a reversed relationship.
* `"Race X Predator"` - pitdrones. Attack alien predators and alien preys.
* `"Race X Shock"` - shock troopers and voltigores.
* `"Player Ally Military"` - ally opfor soldiers. Will attack human passive and player ally if `opfor_grunts_dislike_civilians` feature is set to true (the Opposing Force behavior).
* `"Blackops"` - used by blackops assassins (if `blackops_classify` feature is set to true). Act as enemies to everyone else.
* `"Snark"` - used by snarks. Will attack gargs, but ignore alien military.
* `"Gargantua"` - used by gargs. Will be attacked by snarks.

Example:

```json
{
    "template_name": {
        "classify": "Player Ally"
    }
}
```

### health

Default health amount for the monster belonging to this template. This is a [skill based value](#skill-based-value).

```json
{
    "template1": {
        "health": 100
    },
    "template2": {
        "health": [90, 100, 110]
    },
    "template3": {
        "health": "agrunt_health"
    }
}
```

### size

The object with properties `min` and `max` each is 3-element array defining the mins and maxs for the Bounding Box:

```json
{
    "template_name":
    {
        "size": {
            "mins": [-40, -40, 0],
            "maxs": [40, 40, 200]
        }
    }
}
```

This affects monsters, pickable items (ammo, healthkits, batteries, etc.), [ammo_spore]({{< ref ammo_spore >}}), [item_airtank]({{< ref item_airtank >}}), [item_nuclearbomb]({{< ref item_nuclearbomb >}}), xen plants.

Instead of the object you can also set one of the named presets:

* `"snark"` - same size as snarks: `[-4, -4, 0]` - `[4, 4, 8]`.
* `"headcrab"` - same size as headcrabs: `[-12, -12, 0]` - `[12, 12, 24]`.
* `"small"` - same size as houndeyes: `[-16, -16, 0]` - `[16, 16, 36]`. The resulting size (but not mins and maxs) also equals to the size of the crouching player.
* `"human"` - same size as humanoid characters: `[-16, -16, 0]` - `[16, 16, 72]`.
* `"large"` - same size as bullsquids and alien grunts: `[-32, -32, 0]` - `[32, 32, 64]`.
* `"item"` - default size for pickable items: `[-16, -16, 0]` - `[16, 16, 16]`.
* `"small_item"` - `[-12, -12, 0]` - `[12, 12, 12]`.
* `"sodacan"` - size of the soda can: `[-8, -8, 0]` - `[8, 8, 8]`.

```json
{
    "template_name": {
        "size": "headcrab"
    }
}
```

### collision_box

Some monsters define the so called Object Collision Box which is different from their base size. This is required for the hitscan attacks and projectile of null size to properly hit the model. E.g. the alien grunt's Object Collision Box is higher than his defined size. Otherwise you wouldn't be able to hit his head.

Most entities has their collision box to match the size. However some monsters redefine their collision box to match the model dimensions. If you change the `size` for such monsters, you may want to change the `collision_box` as well. The list of monsters who redefine their collision box:

* monster_alien_grunt
* monster_alien_tor
* monster_apache
* monster_archer
* monster_babygarg
* monster_bigmomma
* monster_garganuta
* monster_geneworm
* monster_leech
* monster_nihilanth
* monster_robocop
* monster_tentacle

### blood

Blood properties. Can be defined in two forms: as a string or as an object. If it's a string, then it's just a blood color. Example:

```json
{
    "template_name": {
        "blood": "red"
    }
}
```

Possible values for blood colors:

* `"red"` - red (human) blood.
* `"yellow"` - yellow (alien) blood.
* `"no"` - don't bleed.
* `"darkred"`
* `"brightyellow"` - brighter yellow
* `"green"`
* `"white"`
* `"grey"` or `"gray"`
* `"brown"`
* `"olive"` - dirty/tinted green
* `"greygreen"` or `"graygreen"`
* `"orange"`
* `"goldish"` - bright orange
* `"peach"`
* `"magenta"`
* `"tan"`
* `"blue"`
* `"darkblue"`
* `"bluish"` - bluish/navy

If it's an object, it has the following properties:

* `"color"` - same as a string form. Just the blood color.
* `"by_hitgroup"` - an array that allows to set different blood colors depending on the [hitgroup]({{< ref hitgroups >}}) that was hit. Each item in the array is an object of the following properties:
    - `"hitgroup"` - an integer or a string representing a [standard hitgroup](#hitgroup).
    - `"color"` - the name of the blood color for this hitgroup.

In the following example we set the main blood color of zombie to red, and the head blood color to yellow:

```json
{
    "monster_zombie": {
        "gib_visual": {
            "model": "models/agibs.mdl"
        },
        "blood": {
            "color": "red",
            "by_hitgroup": [
                {
                    "hitgroup": "head",
                    "color": "yellow"
                }
            ]
        }
    }
}
```

Note that the main blood color can change the default gib model for a monster. So we explicitly set the gib model to alien type.

### field_of_view

Default field of view of the monster belonging to this template. A number in range `[-1, 1]` where -1 means the full view in all directions and values closer to 1 mean narrower angle. The angle at which the monster can detect enemies depends on the field of view. If the monster has a full view it can't be ambushed from the back.

```json
{
    "template_name": {
        "field_of_view": -0.3
    }
}
```

One of the predefined presets can be used instead:

* `"full"` - full view. Used by controllers and turrets.
* `"wide"` - wide view. Used by humans and vortigaunts.
* `"average"` - used by bullsquids and alien grunts.
* `"tunnel"` - used by headcrabs and houndeyes.
* `"narrow"` - narrow view. No monsters use it by default.

```json
{
    "template_name": {
        "field_of_view": "wide"
    }
}
```

### material

The one-letter string of the [material]({{< ref materials >}}) name. The hit sounds on the entity will be played based on the material type. By default entities are perceived to be of the default material.

```json
{
    "item_recharge": {
        "material": "M"
    },
    "monster_sentry": {
        "material": "Y"
    },
    "monster_bullchicken": {
        "material": "W"
    }
}
```

### visuals

The object consisting of the entries of the [visual]({{< ref visuals >}}) replacements. The entry key must be the name of the existing visual, used by a monster (consult the monster's entity page, e.g. [monster_bullchicken]({{< ref "monster_bullchicken/#visuals" >}})). The entry value should be either the name of the replacement visual from *templates/visuals.json* or the object defining the replacement visual.

{{% details title="Example" %}}

```json
{
    "bullsquid_template": {
        "visuals": {
            "Bullsquid.Spit": {
                "model": "sprites/mommaspit.spr",
                "color": [100, 255, 0],
                "scale": 1.5
            },
            "Bullsquid.Fleck": "CustomBullsquid.Fleck"
        }
    }
}
```

In this example we redefine some properties of the `Bullsquid.Spit` visual for a monster belonging to the `bullsquid_template` template. The `Bullsquid.Fleck` is also replaced with `CustomBullsquid.Fleck` which is expected to be defined in the *templates/visuals.json*. The latter approach allows to define the visual once and reuse it in many templates. The former approach might be more convenient because it allows you to define the visual in the template file.

{{% /details %}}

### soundscripts

The object consisting of the entries of the [soundscript]({{< ref soundscripts >}}) replacements. The entry key must be the name of the existing soundscript, used by a monster (consult the monster's entity page, e.g. [monster_bullchicken]({{< ref "monster_bullchicken/#soundscripts" >}}). The entry value should be either the name of the replacement soundscript from *sound/soundscripts.json* or the object defining the replacement soundscript.

{{% details title="Example" %}}

```json
{
    "bullsquid_template": {
        "soundscripts": {
            "Bullsquid.Attack": {
                "waves": ["bullsquid_hl2/attack2.wav", "bullsquid_hl2/attack3.wav"],
                "pitch": 110
            },
            "Bullsquid.Growl": "Bullsquid_HL2.Growl"
        }
    }
}
```

In this example we redefine some properties of the `Bullsquid.Attack` soundscript for a monster belonging to the `bullsquid_template` template. The `Bullsquid.Growl` is also replaced with `Bullsquid_HL2.Growl` which is expected to be defined in the *sound/soundscripts.json*. The latter approach allows to define the soundscript once and reuse it in many templates. The former approach might be more convenient because it allows you to define the soundscript in the template file.

{{% /details %}}

### sound_replacement

The object consisting of the entries where the key is a path to the original sound and the value is a path to the custom sound which will be played instead. It's rare that you would need this. It's better to rely on soundscripts when possible.

{{% details title="Example" %}}

```json
{
    "fem_scientist": {
        "sound_replacement": {
            "scientist/sci_pain1.wav" : "colette/colette_pain0.wav",
            "scientist/sci_pain2.wav" : "colette/colette_pain1.wav",
            "scientist/sci_pain3.wav" : "colette/colette_pain2.wav",
            "scientist/sci_pain4.wav" : "colette/colette_pain3.wav",
            "scientist/sci_pain5.wav" : "colette/colette_pain0.wav",
        }
    }
}
```

{{% /details %}}

### precached_sounds

An array of additionally sounds to precache (so they can be played in game). This is useful when the model has some sound events and the entity implementation doesn't acknowledge these sounds. For example, the gonome model from Opposing Force refers to **gonome/gonome_step1.wav** and **gonome/gonome_step2.wav** in the running animations. These sounds do not exist in the game, but even if you put sounds with such names in the game resources it won't work, because they're not being precached by the game-code. The `precached_sounds` allows to specify the extra sounds to precache for an entity.

```json
{
    "monster_gonome": {
        "precached_sounds": ["gonome/gonome_step1.wav", "gonome/gonome_step2.wav"],
    }
}
```

If you don't want to specify the sounds manually you can rely on `autoprecache_sounds` instead.

[Known issue](#model-sound-precaching-issue)

### autoprecache_sounds

A boolean property which, if set to `true`, makes the entity belonging this template automatially precache all sounds referred in the model by the sound events. The sound events are `1004`, `1008`, `1011`, `1012`, `1013`. See also: [Model animation events]({{< ref "model animation events" >}}).

```json
{
    "monster_gonome": {
        "autoprecache_sounds": true
    }
}
```

[Known issue](#model-sound-precaching-issue)

### precached_soundscripts

An array of additional soundscripts to precache. This is useful when the model has some soundscript events (`1014`) and the entity implementation doesn't acknowledge these soundscripts.

```json
{
    "monster_gonome": {
        "precached_soundscripts": ["Gonome.CustomSoundScript1", "Gonome.CustomSoundScript2"]
    }
}
```

If you don't want to specify the soundscripts manually you can rely on `autoprecache_soundscripts` instead.

[Known issue](#model-sound-precaching-issue)

### autoprecache_soundscripts

A boolean property which, if set to `true`, makes the entity belonging this template automatially precache all soundscripts referred in the model by the soundscript events (`1014`). See also: [Model animation events]({{< ref "model animation events" >}}).

```json
{
    "monster_gonome": {
        "autoprecache_soundscripts": true
    }
}
```

[Known issue](#model-sound-precaching-issue)

### size_for_grapple

Defines the monster interaction with barnacle grapple (`weapon_grapple`). Possible values:

* `"no"` - no interaction. Grapple can't latch on the target.
* `"small"` - grapple pulls the target to the player (e.g. headcrabs).
* `"medium"` - grapple pulls the player to the target.
* `"large"` - currently the same effect as `medium`.
* `"fixed"` - grapple pulls the player to the target and the barnacle's tongue tip stays at the point of latching. The target is expected to be unmovable.

### speech_prefix

Defines the speech prefix for the monster's sentences. E.g. if the template is applied to the scientist, and the speech prefix is `"FEM"` the scientist will replace `SC_` with `FEM_` when playing the sentences: `FEM_HELLO` instead of `SC_HELLO`, etc.

Currently this affects only limited number of monsters:

* [monster_barney]({{< ref monster_barney >}})
* [monster_barniel]({{< ref monster_barniel >}})
* [monster_civilian]({{< ref monster_civilian >}})
* [monster_cleansuit_scientist]({{< ref monster_cleansuit_scientist >}})
* [monster_drillsergeant]({{< ref monster_drillsergeant >}})
* [monster_human_grunt_ally]({{< ref monster_human_grunt_ally >}})
* [monster_human_grunt_medic]({{< ref monster_human_medic_ally >}})
* [monster_human_grunt_torch]({{< ref monster_human_torch_ally >}})
* [monster_kate]({{< ref monster_kate >}})
* [monster_otis]({{< ref monster_otis >}})
* [monster_recruit]({{< ref monster_recruit >}})
* [monster_scientist]({{< ref monster_scientist >}})

### squad_capability

Defines the squad capabilities of the monster. It has the following properties:

* `"can_recruit"` - whether the monster can recruit other monsters into squad, i.e. whether he can be a squad leader. Some monsters that are able to be part of the squad, can't form squads by themselves. Examples: vortigaunts and female assassins. Set this to `true` to allow monsters belonging to this entity template to form squads.
* `"deny_recruiting"` - whether the monster will refuse to be included in the implicit (i.e. unnamed) squads. If the monster is explicitly set to be part of squad in the level editor, he still will join the squad.
* `"allow_different_classification"` - whether the monster can form squads with monsters of different relationship classification (it still requires monsters to not be enemies). By default monsters can form squads only with monsters of the same relationship classification (e.g. human military can form squads only with human military despite having non-enemy relationship with machine classification).
* `"require_same_classname"` - whether the monster requires the other monster to be of the same classname in order to form a squad. E.g. `monster_houndeye` can form squads only with other houndeyes by default.
* `"require_same_ent_template"` - whether the monster require the other monster to be of the same entity template in order to form a squad.

{{% hint info %}}
The default squad capabilities are different depending on the monster's class. If some property is omitted the default one for the monster class will be used.
{{% /hint %}}

{{% details title="Example" %}}
```json
{
    "special_vort": {
        "squad_capability": {
            "can_recruit": true,
            "deny_recruiting": false,
            "allow_different_classification": false,
            "require_same_classname": true,
            "require_same_ent_template": true
        }
    }
}
```
{{% /details %}}

{{% hint warning %}}
Not all monsters affected by these properties. The list of affected monsters currently includes:

* All grunt-like monsters, like human grunts, heavy weapons grunts, male assassins, shock troopers and robogrunts.
* Houndeyes
* Bullsquids
* Zombies
* Alien slaves
* Alien grunts
* Gargantuas (note that they have a separate relationship classification by default, so they won't participate in squads of other aliens).
* Alien controllers
* Big Momma
* Female assassins
* All talk monsters like security guards, scientists and opfor human grunts.
* Pitdrones
* Voltigores
* Gonomes
* Panthereyes
{{% /hint %}}

### open_door_capability

Defines whether the monster can open doors. For example, alien slaves and zombies can open doors by default, while pitdrones and alien grunts can't. This property allows the change the monster's capability.

Example:

```json
{
    "special_pitdrone": {
        "open_door_capability": true
    }
}
```

### primary_weapon

Primary weapon parameters for monsters that use weapons (see the list below). The property is an array of objects. Each object has the following properties:

* `"weapons"` - the value of the monster's `weapons` parameter to match against. This is usually a power of 2 number (1, 2, 4, 8, etc.), but in general you can think of it as of a bit flag. Optional.
* `"max_clip"` - override the max clip. `0` means an infinite clip (no reload required). Optional. If set to non-zero and the monster doesn't have the `ACT_RELOAD` sequence the monster will perform reload without any animation, almost instantly.

{{% details title="Example" %}}

```json
{
    "monster_human_grunt": {
        "primary_weapon": [
            {
                "weapons": 8,
                "max_clip": 2
            }
        ]
    },
    "monster_barney": {
        "primary_weapon": [
            {
                "max_clip": 17
            }
        ]
    }
}
```

Here we change the clip size for human grunt's shotgun (while leaving its MP5 capacity default).

We also set the clip size for barney so he will use the reload animation in order to reload after depleting the clip.
{{% /details %}}

The first matching object from the array is used. The `"weapons"` match works like this:

* If `"weapons"` property is missing, the match is successful.
* If the value from `"weapons"` property equals the monster's `weapons` parameter, the match is successful.
* If the bit AND operation of `"weapons"` property and monster's `weapons` parameter equals the latter, the match is successful.
* Otherwise, the next item in the array is checked. If no more items left in the array, the override is not applied.

Supported monsters:

* [monster_barney]({{< ref monster_barney >}}) - has an infinite clip by default.
* [monster_otis]({{< ref monster_otis >}}) - has an infinite clip by default.
* [monster_barniel]({{< ref monster_barniel >}}) - has an infinite clip by default.
* [monster_kate]({{< ref monster_kate >}}) - has an infinite clip by default.
* [monster_human_grunt]({{< ref monster_human_grunt >}})
* [monster_human_assassin]({{< ref monster_human_assassin >}}) - has an infinite clip by default and the default model lacks the `ACT_RELOAD` sequence.
* [monster_hwgrunt]({{< ref monster_hwgrunt >}}) - has the clip of size 100 by default. Doesn't play the reload animation, rather just waits for minigun to 'cool off' for 1 second at max.
* [monster_human_grunt_ally]({{< ref monster_human_grunt_ally >}})
* [monster_human_grunt_medic]({{< ref monster_human_medic_ally >}})
* [monster_human_grunt_torch]({{< ref monster_human_torch_ally >}})
* [monster_male_assassin]({{< ref monster_male_assassin >}})
* [monster_robogrunt]({{< ref monster_robogrunt >}})
* [monster_shocktrooper]({{< ref monster_shocktrooper >}}) - the clip size can also be configured via the **sk_shocktrooper_maxcharge** skill variable.

### check_melee_attack1

Redefines the check parameters for the monster's primary melee attack. Monsters do some checks before deciding what type of attack (if any) they want to perform, depending on the conditions like distance to the enemy.

This object has following properties:

* `"distance"` - distance from my origin to enemy's origin, in units. Most monsters have this value equal to 64 by default.
* `"dot"` - dot product, a number in range `[0, 1]` representing the angle between monster's facing and the enemy placement relatively to the monster. The closer this value to 1 the narrower the possible field of attack. Most monsters have this value equal to 0.7 by default.

When setting this property you probably also want to change the distance parameter on the corresponding [trace hull attack](#trace_hull_attacks) event. In the model find the animation with `ACT_MELEE_ATTACK1` activity (you'll need a model viewer with support for activity viewing, e.g. HLAM). Then look at events - one of them with a small value should correspond to the trace hull attack. Usually the monster entity page includes the information about events, so you don't need to do the datamining.

### check_melee_attack2

Same as `check_melee_attack1` but for the monster's secondary melee attack.

### trace_hull_attacks

The mapping between animation event indices and trace hull attack redefined parameters.

Most of monster's melee attacks are done via the trace hull check - a small hull does a trace in front of the monster to hit the enemy. If something is found on the way the knockback and punchangle (for player's camera) is applied to the target.

The property keys must be stringified numbers equal to the animation event indices. Each entry can have following properties:

* `"distance"` - distance of the hull check. How much distance in front of the monster should be checked for the hit.
* `"height"` - custom height (relative to the monster's origin) to perform a hull check from. By default for most monsters it's calculated as half of the monster's height, which is good enough for a general case. This property can be a number - a height in units, or a string in the form `"*<number>"` where the `<number>` is a number multiplied by monster's height to get the attack height, e.g. `*0.6`.
* `"punchangle"` - punch angle applied to the player's camera. This is an object with following properties:
    - `"pitch"` - pitch value.
    - `"yaw"` - yaw value.
    - `"roll"`- roll value.
* `"knock"` - knockback velocity applied to the monster or player. This is an object with following properties:
    - `"forward"` - forward velocity. Use negative value to pull the hit target inwards.
    - `"right"` - right velocity. Use negative value to push to the left.
    - `"up"` - upwards velocity.
    - `"player_only"` - whether the knockback is applied to player only.
* `"damage_info"` - [damage info](#damage_info). This allows to change the damage type of the attack and other damage characteristics.
* `"spawn_blood"` - a boolean denoting whether melee attack should make the hit target bleed (if it can) if damage has been dealt.
* `"hit_soundscript"` - a soundscript to play if trace hull attack hit something. Must be either the name of the soundscript from **sound/soundscripts.json** or the object defining the soundscript. You should prefer replacing the monster's soundscript via [soundscripts](#soundscripts) when possible.
* `"miss_soundscript"` - a soundscript to play if trace hull attack didn't hit anything. Must be either the name of the soundscript from **sound/soundscripts.json** or the object defining the soundscript. You should prefer replacing the monster's soundscript via [soundscripts](#soundscripts) when possible.
* `"soundscript"` - a soundscript to play independent of whether the attack hit something or not. This should be played on a different channel than the `"hit_soundscript"` and `"miss_soundscript"`.
* `"soundscript_chance"` - the chance of playing the `"soundscript"`, the value in range `[0.0, 1.0]` where 1.0 means play always. This is 1.0 by default for most attacks, with the exception for zombies and panthereyes who have it set to 0.5 for their attacks by default.
* `"combat_volume"` - the volume (radius) of the AI combat sound produced by the attack, independently of whether it hit something or missed. This is undefined by default (no AI sound will be produced). Enabling `npc_extra_combat_sounds` will provide a default combat volume if it's undefined.

{{% hint warning %}}
The distance must be large enough for the checking hull to leave the monster's geometry.

The distance value must also be in agreement with the `check_melee_attack1` and `check_melee_attack2` conditions to avoid situations when monster thinks they can hit their target but the trace hull attack doesn't propagate far enough to actually hit the target.
{{% /hint %}}

{{% hint warning %}}
The resulting height value (whether it's defined as a constant or as a multiplier for the monster's height) must be at least 18 units for the land monsters. Otherwise the hull check will stop at the ground level (as the monster's origin of the land monsters is at their feet).
{{% /hint %}}

The provided parameters are getting merged with the predefined parameters in-game (depending on the monster). For example, if the attack has the forward knock by default and your definition doesn't mention it, the forward knock is still preserved. You'll need to manually set it to 0 if you don't want it.

{{% details title="Example" %}}
\
Let's say you have a zombie with long arms and you want his attacks to have larger effective distance.

Zombie has following animation events:

* `1` - right arm attack.
* `2` - left arm attack.
* `3` - attack with both arms.

All these events are tied to animations with `ACT_MELEE_ATTACK1` activity.

So, you need to increase the check distance for primary melee attack by configuring `check_melee_attack1` parameters. Then you set custom properties for the events in `trace_hull_attacks`.

```json
{
    "long_arms": {
        "check_melee_attack1": {
            "distance": 100,
            "dot": 0.6
        },
        "trace_hull_attacks": {
            "1": {
                "distance": 110,
                "punchangle": {
                    "roll": -36
                },
                "knock": {
                    "right": -150,
                    "forward": -200
                },
                "spawn_blood": true
            },
            "2": {
                "distance": 110,
                "punchangle": {
                    "roll": 36
                },
                "knock": {
                    "right": 150,
                    "forward": -200
                },
                "spawn_blood": true
            },
            "3": {
                "distance": 110,
                "knock": {
                    "forward": -200
                },
                "spawn_blood": true,
                "damage_info": {
                    "type": ["acid", "poison"],
                    "type_policy": "add"
                },
                "hit_soundscript": {
                    "waves": ["bullchicken/bc_spithit1.wav", "bullchicken/bc_spithit2.wav", "bullchicken/bc_spithit3.wav"]
                },
                "miss_soundscript": {
                    "waves": ["bullchicken/bc_acid1.wav", "bullchicken/bc_acid2.wav"]
                }
            }
        }
    }
}
```

In this example we also set the trace hull attack on event 3 to have acid and poison damage type (in addition to the default slash damage type). We also set the hit and miss soundscripts (the sound channel is automatically set to `"weapon"`).

{{% /details %}}

{{% hint info %}}
You can create your own trace hull attacks without relying on the ones that are supported in the monster's code. Events with numbers in the `[20-999]` range should be safe to use for any monster. In this case the attack won't have any defined knock punch or damage, so you'll need to provide them. You'll also probably want to provide hit and miss soundscripts to play depending on the hit result. You can add unconditionally played sounds to the animation via events (see [model animation events]({{< ref "model-animation-events" >}})) and precache them via [precached_sounds](#precached_sounds) or [autoprecache_sounds](#autoprecache_sounds).
{{% /hint %}}

### leap_attack

The object that redefines the parameters for the monster's leap attack. Currently works only for [headcrabs]({{< ref monster_headcrab >}}), [babycrabs]({{< ref monster_babycrab >}}), [shockroaches]({{< ref monster_shockroach >}}) and [panthereye]({{< ref monster_panthereye >}}).

{{% hint info %}}
This used to be called `"touch_attack"`. The old name is not supported anymore, use `"leap_attack"`.
{{% /hint %}}

{{% details title="Example" %}}

```json
{
    "monster_headcrab": {
        "leap_attack": {
            "damage_info": {
                "type": "poison"
            },
            "punchangle": {
                "pitch": 2,
                "roll": 7
            },
            "spawn_blood": true
        }
    },
    "monster_panthereye": {
        "leap_attack": {
            "max_jump_speed": 800,
            "max_jump_height": 200,
            "spawn_blood": true
        }
    }
}
```
{{% /details %}}

Properties:

* `"damage_info"` - [damage info](#damage_info) type. This allows to change the damage type of the attack and other damage characteristics.
* `"punchangle"` - punch angle applied to the player's camera. This is an object with following properties:
    - `"pitch"` - pitch value.
    - `"yaw"` - yaw value.
    - `"roll"`- roll value.
* `"spawn_blood"` - a boolean denoting whether the touch attack should make the hit target bleed (if it can bleed) if damage has been dealt. Default value is `false`.
* `"max_jump_speed"` - the maximum velocity magnitude of the jump. Default value is 650. Note: old name was `"max_jump_distance"` - the property was renamed to reflect the underlined meaning better. The old name is still supported it's advised to avoid using it. Defining both properties is prohibited.
* `"max_jump_height"` - how far the monster can jump. Default value is 120.
* `"animation_event"` - the animation event that actually launches the monster into the leap attack. Headcrabs, babycrabs and shockroaches set it to 2 by default. The panthereyes use other means to determine the start of the jump (see below). The animation event must be the part of the sequence used to perform a jump. The event mustn't be used by other sequences.
* `"start_frame_fraction"` - a fraction of animation where to actually start the jump. This must be the value between 0 and 1. This is an alternative to `"animation_event"` (these properties can't be defined together), for cases when editing the model events is not an option. E.g. the [panthereye]({{< ref monster_panthereye >}}) sets it to 0.47 by default.
* `"set_touch_early"` - a boolean: whether the touch function is set at the start of the attack animation, rather than at the moment of actual jump start. This is rather technical and you probably don't need to worry about this option. This is `true` for headcrabs, babycrabs and shockroaches, and `false` for panthereyes.
* `"allow_hit_on_ground"` - a boolean: whether the leap attach still can do damage when the monster is already on ground. This is rather technical and you probably don't need to worry about this options. This is `false` for headcrabs, babycrabs and shockroaches, and `true` for panthereyes.
* `"jump_combat_volume"` - the volume (radius) of the AI combat sound produced when monster starts its jump. This is undefined by default (no AI sound will be produced). Enabling `npc_extra_combat_sounds` will provide a default combat volume if it's undefined.
* `"hit_combat_volume"` - the volume (radius) of the AI combat sound produced when monster hits something with a leap attack. This is undefined by default (no AI sound will be produced). Enabling `npc_extra_combat_sounds` will provide a default combat volume if it's undefined.

### take_damage

The rules for how incoming damage is dealt to the entity, depending on the amount of damage, type of damage or even the type of entity who dealt the damage. This allows to make monsters immune, resistant or vulnerable to certain attack types (e.g. think of something like Gargantua being resistant to most types of damage).

`"take_damage"` is an **array** of rules. Each rule is an object that includes *conditions* and *modifier*. Conditions consist of checks against incoming damage type, attacker type, etc. If conditions are met, the modifier is applied to the incoming damage. Otherwise the next rule in the array is examined (if there're any). If none criteria are met, the damage is applied without modifications.

As the rules are checked in order of definition, the more specialized checks must go first, and more general checks can go later.

{{% details title="Example" %}}

```json
{
    "weak_against_bullets_and_player": {
        "take_damage": [
            {
                "conditions": {
                    "dmg_type": ["bullet"]
                },
                "modifier": {
                    "dmg": "*2"
                }
            },
            {
                "conditions": {
                    "attacker": {
                        "classname": ["player"]
                    }
                },
                "modifier": {
                    "dmg": "+20"
                }
            }
        ]
    }
}
```

The entity of `weak_against_bullets_and_player` template will take double damage from bullets. If the damage is not a bullet type, but the attacker is player, the entity will take damage increased by 20. Otherwise, the damage will be applied as is.

{{% /details %}}

{{% hint info %}}
The take damage rules provided in the entity template completely replace the "native" rules the entity might have. So the presence of empty `"take_damage"` array cancels the native resistance the entity might have (e.g. Gargantua's resistance to certain types of damage).
{{% /hint %}}

#### conditions

An object consisting of the following properties:

* `"dmg_type"` - array or single entry of [damage type](#damage_type). The incoming damage type is matched against this set using the `"dmg_type_match"` property.
* `"dmg_type_match"` - how the incoming damage type must be matched against the `"dmg_type"`. Possible values:
    - `"one"` - at least one of the types must match. This is the default (so you can omit defining `"dmg_type_match"` entirely).
    - `"all"` - the incoming damage must include all of the types defined in `"dmg_type"`.
    - `"none"` - the incoming damage must include none of the types defined in `"dmg_type"`.
    - `"exact"` - the set of incoming damage types must be equal to set defined by `"dmg_type"`.
* `"dmg"` - a string defining the comparison to the incoming damage amount. This must start with `<=`, `>=`, `<` and `>` and followed by a number. E.g. `"<=10"`. Possible comparators:
    - `<=` - less or equal.
    - `>=` - greater or equal.
    - `<` - strictly less.
    - `>` - strictly greater.
* `"attacker"` - an attacker [entity filter](#entity_filter). If attacker passes the filter, the criteria is met. The attacker is an entity who initiated the attack. E.g. player or monster.
* `"inflictor"` - an inflictor [entity filter](#entity_filter). If inflictor passes the filter, the criteria is met. The inflictor is an entity that dealt the damage. E.g. a projectile. For hitscan and melee attacks the inflictor is the same as attacker.
* `"self"` - [entity filter](#entity_filter) for the entity itself. This allows to check for own life state, body group value, etc.
* `"attack_affinity"` - the relationship between entity and attacker. This allows to check for friendly fire or self-inflicted harm. Can be a single entry or array of entries. Entries can have following values:
    - `"enemy"` - whether either this entity or attacker see the other one as enemy. If at least one of two entities is hostile to another, the rest of checks are ignored.
    - `"friendly"` - whether this entity sees attacker as ally, or attacker sees this entity as ally.
    - `"self"` - whether this entity inflicted damage on itself (e.g. getting damage from previously thrown grenade).
    - `"neutral"` - whether both entities see each other as neutrals.
* `"gib"` - check the incoming damage for the gibbing rule (whether the monster should turn into gibs on death).
    - `"normal"` - the incoming damage follows normal gibbing rule (gib if the incoming damage in significantly higher than the current health).
    - `"always"` - the incoming damage forces gibbing.
    - `"never"` - the incoming damage is set to never gib the monster.

All properties are optional.

#### modifier

An object consisting of the following properties:

* `"dmg"` - a damage amount modifier. This must be a string starting with `=`, `*`, `+` or `-` and followed by the number or `health` string. If it's set to `health`, the current entity's health value will be used in place of damage value.
    - `=` - set the damage to the provided value. Setting `"=health"` will make an entity to take damage equal to its current health.
    - `*` - multiply the damage by the provided value. This allows to scale the incoming damage. Use values between 0 and 1 to decrease the amount of damage. E.g. setting `"*2"` will double the incoming damage and setting `"*0.5"` will halve it.
    - `+` - increase the damage by the provided value.
    - `-` - decrease the damage by the provided value. Damage can't go lower than 0. If the original damage value is less than provided one, it will be set to 0.
* `"dmg_min_threshold"` - optional numeric value which denotes that the incoming damage can't be decreased lower than this value (e.g. due to `*` or `-` damage modifiers).
* `"skip_damage"` - when set to true, makes entity completely skip taking the damage.
* `"no_blood"` - when set to true, prevents entity from spawning blood.
* `"gib"` - change the gibbing rule.
    - `"normal"` - set normal gibbing rule (gib if the incoming damage is much higher than the current health).
    - `"always"` - force gibbing.
    - `"never"` - don't gib the monster even on high damage.

All properties are optional.

### trace_attack

The rules for how incoming trace attacks affect the entity. Trace attacks are directional attacks that usually lead to displaying effects like blood or ricochet (e.g. when hitting the armor) at the place of hit. Trace attack handling happens **before** the entity takes damage.

Just like [take_damage](#take_damage), `"trace_attack"` is an array of rules. Each rule includes conditions and modifier similar to ones of `"take_damage"`. The difference is that it allows to take into account the monster's hitgroup and modify the damage accordingly and add some visual effects (e.g. ricochet).

As the rules are checked in order of definition, the more specialized checks must go first, and more general checks can go later.

{{% details title="Example" %}}

```json
{
    "armored": {
        "trace_attack": [
            {
                "conditions": {
                    "hitgroup": 10,
                    "dmg_type": ["bullet", "slash", "club"]
                },
                "modifier": {
                    "dmg": "-20",
                    "dmg_min_threshold": 0.01,
                    "hitgroup": "head"
                },
                "threshold_effects": {
                    "ricochet": {}
                },
            },
            {
                "conditions": {
                    "hitgroup": ["chest", "stomach"],
                    "dmg_type": ["bullet", "slash", "club"]
                },
                "modifier": {
                    "dmg": "*0.5"
                }
            }
        ]
    }
}
```

In this example if hitgroup 10 is hit by bullet or melee attack, the incoming damage is decreased by 20 and the perceived hitgroup is changed to head hitgroup. If damage has crossed the minimum threshold, the threshold effects are played (ricochet in this case).

If stomach or chest are hit with bullet or melee attack the incoming damage is halved.

{{% /details %}}

{{% hint info %}}
Generally there's no point in defining `"trace_attack"` rules if you're not going to check for hitgroups or add visual effects. Just use `"take_damage"` instead.
{{% /hint %}}

{{% hint info %}}
The trace attack rules provided in the entity template completely replace the "native" rules the entity might have. So the presence of empty `"trace_attack"` array cancels the native resistance and effects the entity might have (e.g. Gargantua's resistance to certain types of damage and ricochet effect).
{{% /hint %}}

#### conditions

Has same properties as conditions of [take_damage](#take_damage), but also has [hitgroup]({{< ref hitgroups >}}) related checks:

* `"hitgroup"` - a single entry or array of hitgroups to test against. Entries can be numbers representing the hitgroup value in the model (e.g. stomach hitgroup has a number 3) or they can be strings corresponding to the [standard hitgroups](#hitgroup).
* `"invert_hitgroup_check"` - a boolean. Whether to invert the hitgroup check, i.e. instead of testing whether the hitgroup is from specified the set, test that the hitgroup is not in the set.

#### modifier

Has same properties as modifier of [take_damage](#take_damage), but also provides a way to modify the perceived hitgroup:

* `"hitgroup"` - a single entry to change the perceived hitgroup to. This is useful with custom hitgroups in order to change them into some [standard one](#hitgroup), so the hitgroup damage multiplier (e.g. for headshots) is properly applied and monster knows their last body part that took damage to play a proper death animation in case of death.

{{% hint info %}}
You can omit the modifier completely if you want just to play `effects`.
{{% /hint %}}

#### effects

An object that allows to add some visual effects at the hit location when conditions are met. It has following properties:

* `"ricochet"` - an object describing the ricochet effect (ricochet sprite and streaks). Example: shooting at the Barney's helmet.
    - `"certain_on_new_frame"` - whether the ricochet has 100% chance of playing if entity was hit for the first time on the current frame. This is `true` by default.
    - `"chance"` - chance of playing ricochet effect, in range `[0.0, 1.0]` where 0.0 means zero chance of playing, 1.0 means 100% chance (and 0.5 means 50% chance). If `certain_on_new_frame` set to `true` and entity wasn't yet hit on the current frame the chance is ignored (i.e. the ricochet always plays). If it was already hit on the current frame or `certain_on_new_frame` set to `false`, the ricochet is playing randomly depending on the chance. Default chance is `0.0`.
    - `"scale"` - scale of ricochet sprite. Can be [range]({{< ref "JSON/#range" >}}). The default scale is `1.0`.
    - All properties are optional. You can define an empty object to get the effect.
* `"tracer"` - an object describing the tracer effect (single tracer line) that is displayed at the direction opposite to the direction of attack. Example: shooting at the alien grunt's armor.
    - `"certain_on_new_frame"` - similar to one for `ricochet` effect, but set to `false` by default.
    - `"chance"` - same as for `ricochet` effect. The default chance is `1.0`.
    - `"variance"` - the random variance of tracer direction. The default variance is `0.3`.
    - All properties are optional. You can define an empty object to get the effect.

#### threshold_effects

Same as `effects`, but plays only if `dmg_min_threshold` has been applied. `effects` are still played independently.

### children

This property configures the monster's children. E.g. grunts supplied by the [monster_osprey]({{< ref monster_osprey >}}) or babies delivered by [monster_bigmomma]({{< ref monster_bigmomma >}}). This allows to change the children's classname in order to spawn a different monster and provide custom properties for the spawned entity.

The children can be configured in two ways: via the object and via the array (if you want to have multiple children variants).

The following example will make `monster_bigmomma` spawn grown headcrabs instead of babycrabs. This will also apply a `"headcrab_black"` template to the spawned entity.

```json
{
    "monster_bigmomma": {
        "children": {
            "classname": "monster_headcrab",
            "parameters": {
                "ent_template": "headcrab_black"
            }
        }
    }
}
```

* `"classname"` - the classname of the monster to spawn. It can be anything really, but the parent usually expects the children to be monster entities. This property is optional - if it's not set the default child classname will be used, e.g. `monster_babycrab` in case of `monster_bigmomma`.
* `"parameters"` - the object of key-value parameters like they're set in the level editor (the internal names should be used for keys and values, like if the *SmartEdit* is toggled). Examples of keys: `"ent_template"`, `"health"`, `"weapons"`. The values can be strings or numbers.

The following example demonstrates how the children array can be used to allow spawning monsters with different parameters:

```json
{
    "monster_osprey": {
        "children": [
            {
                "parameters": {
                    "weapons": 3
                },
                "chance": 0.5
            },
            {
                "parameters": {
                    "weapons": 10
                },
                "chance": 0.25
            },
            {
                "parameters": {
                    "weapons": 5
                },
                "chance": 0.25
            }
        ]
    }
}
```

This uses the array form of `"children"` property, introducing another sub-property:

* `"chance"` - the chance of spawning this particular variant of the child relatively to chances of other children. This can be any positive number. This is an optional property - the default chance is 1.

In this example:

* The classname is not explicitly set, so the Osprey uses the default one (`monster_human_grunt` or `monster_human_grunt_ally` depending on its properties).
* It sets 50% chance of spawning the human grunt with 9mmAR and handgrenades (`weapons` value 3).
* It sets 25% chance of spawning the human grunt with shotgun and handgrenades (`weapons` value 10).
* It sets 25% chance of spawning the human grunt with 9mmAR and AR grenades (`weapons` value 5).

The following example demonstrates how the monster can spawn mixed children, i.e. children of different classnames:

```json
{
    "monster_osprey": {
        "children": [
            {
                "classname": "monster_human_grunt"
            },
            {
                "classname": "monster_hwgrunt"
            },
            {
                "classname": "monster_male_assassin"
            },
            {
                "classname": "monster_robogrunt"
            }
        ]
    }
}
```

Here it's using the array form again, with equal chances for each monster type to spawn.

The list of monsters who is capable of spawning children:

* [monster_alien_slave]({{< ref monster_alien_slave >}}) - spawns [monster_snark]({{< ref monster_snark >}}) or [monster_headcrab]({{< ref monster_headcrab >}}) (depends on the chosen weapon).
* [monster_alien_tor]({{< ref monster_alien_tor >}}) - spawns [monster_alien_grunt]({{< ref monster_alien_grunt >}}).
* [monster_bigmomma]({{< ref monster_bigmomma >}}) - spawns [monster_babycrab]({{< ref monster_babycrab >}}).
* [monster_osprey]({{< ref monster_osprey >}}) - spawns [monster_human_grunt]({{< ref monster_human_grunt >}}) or [monster_human_grunt_ally]({{<  ref monster_human_grunt_ally>}}) depending on the Grunt Type parameter.
* [monster_blkop_osprey]({{< ref monster_blkop_osprey >}}) - spawns [monster_male_assassin]({{< ref monster_male_assassin >}}).
* [monster_shocktrooper]({{< ref monster_shocktrooper >}}) - drops [monster_shockroach]({{< ref monster_shockroach >}}) on death.
* [monster_geneworm]({{< ref monster_geneworm >}}) - spawns [monster_shocktrooper]({{< ref monster_shocktrooper >}}) after taking enough damage.

### equipment_drop

An array that defines the item drop from the monster depending on monster's `weapons` value. This allows, for example, to make `monster_human_grunt` drop something else instead of [weapon_9mmAR]({{< ref weapon_9mmAR >}}) or [weapon_shotgun]({{< ref weapon_shotgun >}}).

Example:

```json
{
    "monster_human_grunt": {
        "equipment_drop": [
            {
                "weapons": 1,
                "classname": "weapon_smg"
            },
            {
                "weapons": 8,
                "classname": "weapon_shotgun"
            },
            {
                "weapons": 4,
                "classname": "ammo_ARgrenades",
                "at_position": "body"
            }
        ]
    },
    "monster_male_assassin": {
        "equipment_drop": [
            {
                "weapons": 1,
                "classname": "weapon_rifle"
            },
            {
                "weapons": 8,
                "classname": "weapon_sniperrifle"
            },
            {
                "weapons": 4,
                "classname": "ammo_ARgrenades",
                "at_position": "body"
            }
        ]
    }
}
```

This makes human grunts and male assassins drop [weapon_smg]({{< ref weapon_smg >}}) and [weapon_rifle]({{< ref weapon_rifle >}}) instead of `weapon_9mmAR`.

Currently this property affects only the following monsters:

* [monster_barney]({{< ref monster_barney >}})
* [monster_barniel]({{< ref monster_barniel >}})
* [monster_human_grunt]({{< ref monster_human_grunt >}})
* [monster_human_grunt_ally]({{< ref monster_human_grunt_ally >}})
* [monster_human_grunt_medic]({{< ref monster_human_medic_ally >}})
* [monster_human_grunt_torch]({{< ref monster_human_torch_ally >}})
* [monster_kate]({{< ref monster_kate >}})
* [monster_male_assassin]({{< ref monster_male_assassin >}})
* [monster_otis]({{< ref monster_otis >}})
* [monster_robogrunt]({{< ref monster_robogrunt >}})

Behavior details:

* If the monster's *weapons* value matches several entries, the items will be spawned for each match.
* Defining the `equipment_drop` completely replaces the item drop rules for the monster. I.e. you can't just replace one weapon drop with another - you must define the full list.
* Setting an *empty* array (`[]`) removes the item drop and the monster won't change its model to non-weapon body on death.

Each array item can have the following properties:

* `"weapons"` - the value of the monster's `weapons` parameter to match against. This is usually a power of 2 number (1, 2, 4, 8, etc.), but in general you can think of it as of a bit flag. This property is optional - if it's not defined, the drop is unconditional (you can also use [loot_drop](#loot_drop) for the drop that doesn't depend on the `weapons` parameter).
* `"weapons_match"` - the type of `weapons` match. Optional. Possible values:
    - `"one"` - at least one bit must match. This is the default option.
    - `"all"` - the monster's `weapons` parameter must contain all the bits from the `weapons` property of the array item.
    - `"none"` - none of the bits must match.
    - `"exact"` - the exact equality is expected. Use this if you want to check for the `0` value.
* `"classname"` - the classname of the dropped item. This is a required property.
* `"ent_template"` - the entity template name or the in-place entity template definition for the dropped item. Optional.
* `"at_position"` - the position to spawn the dropped item at. Optional. Possible values:
    - `"gun"` - at gun position (depends on the monster's usually an attachment on the hand). This is the default value.
    - `"body"` - at *body* position, usually somewhere between the monster's center and the head. This suits for non-weapon drops (otherwise it would look weird to drop an item from the same place as a weapon).

### loot_drop

Defines additional items dropped from monster when it dies or [func_breakable]({{< ref func_breakable >}}) when it gets destroyed.

{{% hint info %}}
Loot drop doesn't interfere with weapons and items the monster drops by default (e.g. `monster_human_grunt` dropping his weapon). Loot drops are extra items. To modify the 'native' drop use [equipment_drop](#equipment_drop).
{{% /hint %}}

Loot can be defined in 2 forms: as an array and as an object.

Array example:

```json
{
    "monster_zombie": {
        "loot_drop": [
            {
                "classname": "ammo_9mmAR",
                "chance": 0.3
            },
            {
                "classname": "item_healthkit",
                "ent_template": "custom_healthkit",
            },
            {
                "classname": "item_battery",
                "ent_template": {
                    "own_visual": {
                        "model": "models/w_custom_battery.mdl"
                    }
                }
            },
            {
                "classname": "item_pickup",
                "pickup_name": "battery_blue",
                "chance": 0.5
            }
        ]
    }
}
```

This defines 4 items which may drop from zombie upon its death. Each entry can have following properties:

* `"classname"` - the entity classname to spawn.
* `"ent_template"` - the entity template name or the in-place entity template definition to apply to the spawned item (e.g. if you want items with custom models to be dropped).
* `"pickup_name"` - the [Player Inventory]({{< ref player-inventory >}}) item name. This applied only if the classname is [item_pickup]({{< ref item_pickup >}}).
* `"chance"` - the chance of drop, the number between 0 and 1, where 1 equals 100% chance of drop (this is a default value).
* `"weight"` - if maximum weight is defined (see below), whether the item will drop depends on the weight of other items. Default weight is 1.

Object example:

```json
{
    "monster_zombie": {
        "loot_drop": {
            "items": [
                {
                    "classname": "ammo_9mmAR",
                    "weight": 1
                },
                {
                    "classname": "item_healthkit",
                    "ent_template": "custom_healthkit",
                    "weight": 0.5
                },
                {
                    "classname": "item_pickup",
                    "pickup_name": "battery_blue",
                    "weight": 1.5
                }
            ],
            "max_weight": 2
        } 
    }
}
```

This is similar to array definition, but the item list goes into the `"items"` property. When using the object definition, it becomes possible to define the `"max_weight"` value. The weight sum of dropped items can't exceed the `"max_weight"` value. The items to spawn are chosen in random order from the list until adding the next item would exceed the limit. In this example:

* Monster can drop `ammo_9mmAR` and `item_healthkit` at the same time because the sum of their weights doesn't exceed the maximum.
* Monster can drop `item_pickup` and `item_healthkit` at the same time because the sum of their weights doesn't exceed the maximum.
* Monster can't drop `ammo_9mmAR` and `item_pickup` at the same time because the sum of their weights exceeds the maximum.
* Monster can't drop all 3 items at the same time.

Thus the weights allow to balance how much "goodies" can be dropped from the monster. The empty string (`""`) can be provided as a classname if you want the "empty drop" to have a weight.

The `"chance"` property still can be applied for more randomization.

{{% hint info %}}
If `"max_weight"` is 0 (default) or the list consists of 1 item only, the weight limit is not applied.
{{% /hint %}}

### pain

Monsters have different rules for playing the pain sounds. Some set a delay before playing the pain sound again (e.g. [alien grunts]({{< ref monster_alien_grunt >}})). Some play it by random chance (e.g. [zombies]({{< ref monster_zombie >}})). This object allows to configure the pain sound behavior via the following properties:

* `"delay"` - the minimum interval (in seconds) between pain sounds. Useful to prevent sound spamming when monster is being hit frequently. Can be [range]({{< ref "JSON/#range" >}}).
* `"chance"` - the chance of playing the pain sound when getting damage. Can be used as an alternative to `"delay"` in order to prevent sound spamming. `1.0` means 100% chance. Must be a number larger than `0.0`.
* `"lower_bound_dmg"` - the monster will play pain sound only if damage is strictly higher than this value. This is `0` for most monsters.
* `"allow_when_dying"` - monster is allowed to play pain sound when it's in dying animation.

{{% hint info %}}
If some property is omitted the default one for the monster class will be used.
{{% /hint %}}

{{% details title="Example" %}}
```json
{
    "monster_bullchicken": {
        "pain": {
            "delay": 0.2,
            "chance": 0.5,
            "lower_bound_dmg": 8,
            "allow_when_dying": true
        }
    }
}
```
{{% /details %}}

### skill

An object that allows to override the skill values for the entity template. See also: [Skill variables]({{< ref "skill-variables" >}}).

```json
{
    "custom_vort": {
        "skill": {
            "islave_health": "barney_health",
            "islave_zap_rate": "*1.5",
            "islave_dmg_zap": 40,
            "islave_dmg_claw": [10, 15, 20],

            // ranges are supported:
            "islave_delay_zap": [
                [0.5, 4.0],
                [0.5, 3.5],
                [0.5, 3.0]
            ]
        }
    }
}
```

Each object property represents an override. The keys are the difficulty-independent names of skill variables you want to override (with or without *sk_* prefix). The values can come in various forms:

* As a string - the name of another skill variable (with or without *sk_* prefix). If the replacement variable doesn't exist, the warning is printed in the console and the original is used.
* As a string starting with `*` followed by a number - the number works as a multiplier for the original skill value.
* As a number - the same value will be used on all difficulties.
* As a [range]({{< ref "JSON/#range" >}}) - the same range will be used on all difficulties.
* As an array of three numbers - values for easy, medium and hard difficulties.
* As an array of three [ranges]({{< ref "JSON/#range" >}}) - for easy, medium and hard difficulties.

{{% hint info %}}
Skill values are replaced as whole - it's not possible to replace skill value for a specific difficulty only.
{{% /hint %}}

{{% hint warning %}}
Using multiplier replacements (like `"*1.5"`) don't work with skill variables that fallback to other skill variables values.
{{% /hint %}}

### displayname

Allows to change a default [display name]({{< ref displaynames >}}) for the entity.

```json
{
    "monster_alien_slave": {
        "displayname": "Vortigaunt"
    }
}
```

### pickup

An object that defines pickup-related properties.

#### hud_sprite

The name of the custom HUD sprite to show when the item is picked up. By default the item classname (e.g. `item_battery`) is used as a HUD sprite name.

This property affects only the following items:

* [item_battery]({{< ref item_battery >}})
* [item_healthkit]({{< ref item_healthkit >}})
* [item_longjump]({{< ref item_longjump >}})
* [item_antidote]({{< ref item_antidote >}})
* [item_security]({{< ref item_security >}})
* [item_flashlight]({{< ref item_flashlight >}})
* [item_nvgs]({{< ref item_nvgs >}})
* [item_helmet]({{< ref item_helmet >}})
* [item_armorvest]({{< ref item_armorvest >}})

```json
{
    "custom_healthkit": {
        "pickup": {
            "hud_sprite": "my_healthkit"
        }
    },
    "custom_battery": {
        "pickup": {
            "hud_sprite": "my_battery"
        }
    },
}
```

#### suit_sentence

The sentence to play by HEV suit on the item pickup. This can be a sentence group or a specific sentence (denoted with `!` at the start).

This property affects only the following items:

* [ammo entities]({{< ref ammo-entities >}})
* [item_antidote]({{< ref item_antidote >}}) - uses `!HEV_DET4` by default.
* [item_adrenaline]({{< ref item_adrenaline >}})
* [item_pickup]({{< ref item_pickup >}})
* [item_radiation]({{< ref item_radiation >}})
* [item_security]({{< ref item_security >}})
* `weapon_` entities - the sentence is played only on the first pickup, if the player didn't have a weapon prior.

```json
{
    "item_antidote": {
        "pickup": {
            "suit_sentence": "!HEV_ANTIDOTE"
        }
    },
    "weapon_9mmhandgun": {
        "pickup": {
            "suit_sentence": "!HEV_PISTOL"
        }
    },
    "ammo_9mmclip": {
        "pickup": {
            "suit_sentence": "!HEV_9MM"
        }
    },
}
```

#### suit_sentence_interval

The minimum interval between repeating the same sentence. This is used to prevent HEV suit spamming voice lines on each new pickup. The default value depends on the item type:

* [ammo entities]({{< ref ammo-entities >}}) - 300 (5 minutes)
* [item_antidote]({{< ref item_antidote >}}), [item_pickup]({{< ref item_pickup >}}) and [item_security]({{< ref item_security >}}) - 60 (1 minute).
* `weapon_` entities - 1800 (30 minutes).

### supply

Amount of supplies given by a pickable item. This can be defined in two forms:

* As a [skill based value](#skill-based-value) - the value will replace the default supply amount of the item. For example:
    - Setting it for `item_healthkit` changes how much health points the single healthkit provides.
    - Setting it for `item_battery` changes how much armor points the single battery provides.
    - Setting it for any [pickable ammo entity]({{< ref "ammo-entities" >}}) changes how much ammo points the item provides. This overrides the values from **features/ammo_amounts.cfg**.
    - Setting it for any weapon entity changes the amount of initial ammo provided with the weapon. This overrides the values from **features/ammo_amounts.cfg**.
* As an object that describes all the resources given by this item. This allows to create items that provide both health and armor points at the same time, or sets of different ammo.
    - Setting an object completely overrides what the item provides. So it's possible to make a `item_battery` that provides ammo, but doesn't provide armor.

```json
{
    "ammo_buckshot": {
        "supply": [8, 12]
    },
    "weapon_handgreande": {
        "supply": 1
    },
    "light_armor": {
        "supply": {
            "armor": 40,
            "suit_armor_update": false
        }
    },
    "minihealthkit": {
        "supply": {
            "health": 5,
            "allow_overheal": true
        }
    },
    "minibattery": {
        "supply": {
            "armor": 4,
            "allow_armor_overcharge": true
        }
    },
    "ammobox": {
        "supply": {
            "ammo": {
                "buckshot": [4, 8],
                "9mm": [17, 25],
                "357": 6,
                "bolts": 4,
                "Hand Grenade": 1
            }
        }
    },
    "energypack": {
        "supply": {
            "health": 20,
            "armor": 20,
            "ammo": {
                "uranium": 20
            }
        }
    }
}
```

Properties (for an object form):

* `"health"` - [skill based value](#skill-based-value), an amount of health the item provides.
* `"allow_overheal"` - a boolean. Whether the health points will be added to the player even if their health is already at maximum. This is `false` by default.
* `"allow_medkit_charge"` - a boolean. Whether the excessive health points will be converted to the ammo pool of [weapon_medkit]({{< ref weapon_medkit >}}). This is `true` by default.
* `"armor"` - [skill based value](#skill-based-value), an amount of armor the item provides.
* `"allow_armor_overcharge"` - a boolean. Whether the armor points will be added to the player even if their armor is already at maximum. This is `false` by default.
* `"armor_requires_suit"` - a boolean. Whether taking an armor from this item requires player having a [suit]({{< ref item_suit >}}). This is `true` by default.
* `"suit_armor_update"` - a boolean. Whether taking an armor from this item will schedule the suit armor update sentence (like "power level is 10 percent").
* `"ammo"` - an object, the mapping between the [ammo name]({{< ref "ammo-types" >}}) and the [skill based value](#skill-based-value) which presents the amount of this ammo type to give.
* `"air_time"` - [skill based value](#skill-based-value), seconds of air to refill in player's lungs. Note: this allows to add more air than the player's lungs hold (12 seconds).

{{% hint info %}}
At least one of the following properties must be provided when `"supply"` is defined in the object form:
* `"health"`
* `"armor"`
* `"ammo"`
* `"air_time"`
{{% /hint %}}

The list of entities that support the `"supply"` property:

* [item_healthkit]({{< ref item_healthkit >}})
* [item_battery]({{< ref item_battery >}})
* [item_helmet]({{< ref item_helmet >}})
* [item_armorvest]({{< ref item_armorvest >}})
* [item_shard]({{< ref item_shard >}})
* [item_supply]({{< ref item_supply >}})
* [item_vial]({{< ref item_vial >}})
* [item_airtank]({{< ref item_airtank >}})
* Any [pickable ammo entity]({{< ref "ammo-entities" >}})
* [ammo_spore]({{< ref ammo_spore >}})
* Any weapons that come with ammo. Note: currently weapons don't support the object form, but the `"supply"` can be used to change the initial ammo amount per entity template.

### projectile

An object that defines projectile-related properties.

#### direct_damage_info

The [damage info](#damage_info) object for the projectile contact hit. This can be used to override default damage properties.

```json
{
    "pitdronespike": {
        "projectile": {
            "direct_damage_info": {
                "type": "freeze"
            }
        }
    }
}
```

#### radius_damage_info {#projectile-radius_damage_info}

The [radius damage info](#radius_damage_info) object for the explosive projectiles. This can be used to override default damage properties.

```json
{
    "grenaderound": {
        "projectile": {
            "radius_damage_info": {
                "damage_info": {
                    "type": "shock"
                },
                "radius": 400
            }
        }
    }
}
```

#### aura_radius_damage_info

The [radius damage info](#radius_damage_info) object for projectiles that are capable of dealing damage around them as they travel. This can be used to override default damage properties.

Used by the following projectiles:

* [charged_bolt]({{< ref charged_bolt >}})
* [displacer_ball]({{< ref displacer_ball >}})
* [squidtoxicspit]({{< ref squidtoxicspit >}})

```json
{
    "charged_bolt": {
        "projectile": {
            "aura_radius_damage_info": {
                "damage_info": {
                    "damage": 20,
                    "type": "burn",
                    "type_policy": "replace"
                },
                "radius": 64
            }
        }
    }
}
```

#### effect_flags

An array of pre-defined effect-flags recognized by the engine. Possible item values:

* `"rocketflare"` - a rocket flare effect (used by [rpg_rocket]({{< ref rpg_rocket >}}) and [hvr_rocket]({{< ref hvr_rocket >}}) by default). This produces a white sprite of randomized scale attached to the projectile as well as the small dynamic light.
* `"brightlight"` - a bright light effect - a large dynamic light attached to the projectile.

Set the empty array to override the default effect flags (e.g. to remove the rocket flare from the `rpg_rocket`).

```json
{
    "rpg_rocket": {
        "projectile": {
            "effect_flags": []
        }
    },
    "crossbow_bolt": {
        "projectile": {
            "effect_flags": ["rocketflare"]
        }
    }
}
```

#### detonate_on_touch

Whether the projectile should detonate on touch. This is applicable only to the following projectiles:

* [grenade]({{< ref grenade >}}) (in the hand grenade variant)
* [grenaderound]({{< ref grenaderound >}})
* [spore]({{< ref spore >}}) (unless it's a spore rocket).

Possible values:

* `"damageable"` - detonate only when touching something that can take damage (monsters, breakables, etc.)
* `"aimable"` - detonate only when touching something that the autoaim reacts too (monsters).
* `"any"` - detonate on any touch.
* `true` - same as `"any"`.

For example, this will make hand grenades thrown by both player and monsters detonate on touching anything:

```json
{
    "grenade": {
        "projectile": {
            "detonate_on_touch": "any"
        }
    }
}
```

#### tracer

This object defines tracer effect that travels with a projectile (like the one that is used in Engineer's railgun tracers in Team Fortress Classic).

{{% hint warning %}}
As tracer actually travels independent of the projectile, to avoid confusion this works only with projectiles that fly straight.
{{% /hint %}}

{{% hint warning %}}
Another known bug is related to the fact that entities halve their vertical velocity upon entering water, while tracers don't. This can lead to the visual inconsistencies between the projectile and the tracer.
{{% /hint %}}

{{% hint warning %}}
The tracer will travel in front of the projectile which may look weird. So until it's fixed it's better to use tracers with invisible projectiles.
{{% /hint %}}

Properties:

* `"color"` - [tracer_color](#tracer_color). Default value is no tracer.
* `"scale"` - the scale of the tracer length. Default value is 1. The actual length in units depends on the engine renderer and the projectile speed.

```json
{
    "nail": {
        "visuals": {
            "Nail.Model": {
                "rendermode": "texture",
                "alpha": 0
            }
        },
        "projectile": {
            "tracer": {
                "color": "green"
            }
        }
    }
}
```

### passive_regeneration

Passive health regeneration happens in background no matter what the entity is currently doing. It restores health in fixed intervals by certain amount on each 'tick'.

Passive regeneration is supported by all regular monsters, barnacles, turrets, and also by [breakables]({{< ref func_breakable >}}).

Properties:

* `"delay_after_hurt"` - delay (in seconds) before the entity starts passive regeneration after being hurt. Default value is 5. Setting to 0 will make monster regenerate right away after getting damage.
* `"health_per_update"` - amount of health to restore per regeneration 'tick'. Default value is 0. Set the value to enable passive regeneration.
* `"interval"` - interval (in seconds) between regeneration 'ticks' (updates).
* `"health_fraction_limit"` - the fraction of maximum health the entity will regenerate up to. E.g. set to 0.8 to allow passive regeneration to restore only up to 80% of entity's health. Default value is 1 (i.e. restore up to 100%).
* `"resource_type"` - the resource type to use to restore health. Once the resource is used up, the entity won't be able to regenerate. If not set (default) the resource is not used (like if it was infinite). Possible values:
    - `"standard"` - use the regeneration resource set by [regeneration_resource](#regeneration_resource).
    - `"native"` - use the monster's 'native' resource. Currently only [alien slaves]({{< ref monster_alien_slave >}}) and [human medics]({{< ref monster_human_medic_ally >}}) have the native resource (energy and heal charge).
    - The value can also be an array, e.g. `["standard", "native"]` - the regeneration will use the resources in the specified order (in this example: first spending the `standard` resource and only then spending `native` resource).
* `"play_sprite"` - a boolean. Whether the [PassiveRegen.Sprite]({{< ref "visuals/#regeneration-visuals" >}}) is played during regeneration.
* `"particles_per_update"` - how many [PassiveRegen.Particle]({{< ref "visuals/#regeneration-visuals" >}}) particles are emitted on each regeneration 'tick'.
* `"particles_fade_time"` - how long it takes for particles to fade after their lifetime ends. Default value is 0.5
* `"beams_per_update"` - how many [PassiveRegen.Beam]({{< ref "visuals/#regeneration-visuals" >}}) beams are spawned on each regeneration 'tick'.

{{% details title="Example" %}}
```json
{
    "monster_zombie": {
        "passive_regeneration": {
            "health_per_update": 6,
            "delay_after_hurt": 0.5,
            "play_sprite": true,
            "particles_per_update": 2,
            "beams_per_update": 2,
            "resource_type": "standard"
        },
        "regeneration_resource": {
            "amount": 50
        },
        "visuals": {
            "PassiveRegen.Sprite": {
                "color": [0, 255, 0]
            },
            "PassiveRegen.Particle": {
                "color": [0, 255, 0],
                "alpha": 150
            },
            "PassiveRegen.Beam": {
                "color": [0, 255, 0]
            }
        }
    }
}
```
{{% /details %}}

### active_regeneration

Unlike [passive regeneration](#passive_regeneration) the active regeneration requires the monster to stop and play a sequence in order to replenish its health.

Active regeneration can be used together with passive regeneration, but they won't play at the same time: the passive regeneration won't trigger during the active regeneration sequence.

Active regeneration is supported by all regular land monsters (the flying and swimming monsters currently should stick to passive regeneration).

Properties:

* `"health_per_update"` - same as in [passive regeneration](#passive_regeneration).
* `"interval"` - same as in [passive regeneration](#passive_regeneration).
* `"health_fraction_limit"` - same as in [passive regeneration](#passive_regeneration).
* `"resource_type"` - same as in [passive regeneration](#passive_regeneration).
* `"play_sprite"` - same as in [passive regeneration](#passive_regeneration), but uses [ActiveRegen.Sprite]({{< ref "visuals/#regeneration-visuals" >}}) visual.
* `"particles_per_update"` - same as in [passive regeneration](#passive_regeneration), but uses [ActiveRegen.Particle]({{< ref "visuals/#regeneration-visuals" >}}) visual.
* `"particles_fade_time"` - same as in [passive regeneration](#passive_regeneration).
* `"beams_per_update"` - same as in [passive regeneration](#passive_regeneration), but uses [ActiveRegen.Beam]({{< ref "visuals/#regeneration-visuals" >}}) visual.
* `"health_fraction_combat_trigger"` - if monster's current health gets below this fraction of maximum health during the combat the monster will consider starting the active regeneration AI schedule. Default value is 0.6 (60%).
* `"health_fraction_noncombat_trigger"` - if monster's current health gets below this fraction of maximum health while the monster is not in combat, the monster will consider starting the active regeneration AI schedule. Default value is 1.0 (after any damage taken).
* `"cooldown"` - the minimum delays between active regeneration AI schedules. Default value is 5.
* `"sequence"` - the name of sequence to use for active regeneration animation. Default is empty - the default animation for monster will be used.
* `"early_finish"` - a boolean. Whether to interrupt the sequence when further regeneration is not required (the monster has been healed to the full health) or can't progress (e.g. no resource left). Default value is `false` (play the full animation).

{{% hint info %}}
The duration of active regeneration depends on the animation sequence used. So you must carefully choose the `"health_per_update"` and `"interval"` values to make the regeneration worth playing the sequence.

By default most monsters use their `ACT_IDLE` animations during the active regeneration. The following monsters will use the `ACT_COWER` animations and fallback to `ACT_IDLE` if `ACT_COWER` is not available:

* [monster_human_grunt]({{< ref monster_human_grunt >}})
* [monster_human_grunt_ally]({{< ref monster_human_grunt_ally >}})
* [monster_human_grunt_medic]({{< ref monster_human_medic_ally >}})
* [monster_human_grunt_torch]({{< ref monster_human_torch_ally >}})
* [monster_male_assassin]({{< ref monster_male_assassin >}})
* [monster_robogrunt]({{< ref monster_robogrunt >}})
* [monster_shocktrooper]({{< ref monster_shocktrooper >}})
{{% /hint %}}

{{% hint info %}}
Active regeneration can be interrupted by heavy damage (what exactly monster considers to be heavy damage depends on its maximum health).
{{% /hint %}}

{{% details title="Example" %}}
```json
{
    "monster_alien_grunt": {
        "active_regeneration": {
            "health_per_update": 10,
            "play_sprite": true,
            "particles_per_update": 4,
            "beams_per_update": 4,
            "cooldown": 8,
            "health_fraction_combat_trigger": 0.75,
            "sequence": "threat",
            "early_finish": true
        },
        "visuals": {
            "ActiveRegen.Sprite": {
                "color": [0, 255, 255],
            },
            "ActiveRegen.Particle": {
                "color": [0, 255, 255],
                "alpha": 200,
                "sprite": "sprites/arrow1.spr"
            },
            "ActiveRegen.Beam": {
                "color": [0, 255, 255],
                "width": 16
            }
        }
    }
}
```
{{% /details %}}

### regeneration_resource

An object representing the *standard* regeneration resource possibly used by [passive regeneration](#passive_regeneration) or [active regeneration](#active_regeneration).

Properties:

* `"amount"` - initial amount of regeneration resource. This is a [skill based value](#skill-based-value).

### power_shield

Power shield (armor) configuration for monsters. The power shield acts as an additional layer of health. It has its own visual impact effects and with full damage absorption it prevents monster from bleeding until the shield is broken.

{{% hint warning %}}
Power shield currently works only on monsters, but it doesn't work properly on [monster_apache]({{< ref monster_apache >}}) and [monster_osprey]({{< ref monster_osprey >}}) and probably some other special monsters.
{{% /hint %}}

Properties:

* `"armor"` - the amount of armor (strength) the power shield has (it's also the maximum shield value). This is a [skill based value](#skill-based-value). This must be higher than 0 to enable the power shield (except for [monster_kingpin]({{< ref monster_kingpin >}}) has the shield enabled by default).
* `"absorption"` - fraction of incoming damage that the shield suffers. This is a [skill based value](#skill-based-value). Should be a value in range (0, 1]. E.g. the value 0.8 means, that in case the monster takes 100 points of damage, 80 goes to the shield and 20 goes to the health. The default value is 1.0, i.e. the shield provides full protection to the monster's health, until depleted.
* `"render_shield"` - a boolean; whether to apply shield render properties on the monster's model when it takes damage. This is `true` by default. See [power shield visuals]({{< ref "visuals/#power-shield-visuals" >}}) (**PowerShield.Render**).
* `"render_impact_debris"` - a boolean; whether to spawn the debris (sprite or model) at the point of impact when shield is getting damage. This is `true` by default. See [power shield visuals]({{< ref "visuals/#power-shield-visuals" >}}) to configure the debris visual. If color of **PowerShield.Debris** is not defined it will use the **PowerShield.Render** color. The actual size of the debris scales depending on the damage. The maximum is 3 times larger than the scale defined in the visual.
* `"render_impact_particles"` - a boolean; whether to spawn a bunch of small particles at the point of impact when shield is getting damage (similar to Quake II). This is `false` by default. The number of the particles depends on the amount of damage the shield suffers (similar to blood). If you want to use this effect it's recommended to ensure the **sprites/dot_index.spr** exists in the mod resources (distributed with the sample mod). The color of particles depends on the **PowerShield.Render**.
* `"take_damage"` - the array of rules that control how much damage the shield suffers depending on the incoming damage parameters (like type, etc.). The rule is applied *after* the [take_damage](#take_damage}) rules. Each rule is an object with following properties:
    - `"conditions"` - same as [take_damage conditions](#conditions). Note: the passed damage value is how much damage the shield suffers (considering the absorption rate), and therefore can't surpass the current armor value.
    - `"dmg_factor"` - the multiplier for the damage amount the shield suffers. This is 1.0 by default. Values less than 1.0 make the power shield resistant to certain attacks. Values more than 1.0 make the power shield vulnerable to certain attacks. No matter how much the damage value is altered, it won't affect how much damage goes to the monster's health if the shield gets depleted.
* `"reserve"` - the amount of power "reserve" that can be used to restore shield after it gets damage (i.e. used for shield regeneration). This is a [skill based value](#skill-based-value). This is not defined by default, except for [monster_kingpin]({{< ref monster_kingpin >}}) who has the default power shield reserve.
* `"recharge"` - an object that defines properties related to the shield recharging (regeneration). Properties:
    - `"delay_after_hurt"` - delay (in seconds) before the entity starts shield regeneration after its shield took damage. Default value is 3. 
    - `"interval"` - interval (in seconds) between shield regeneration 'ticks' (updates). Default values is 0.5.
    - `"armor_per_update"` - amount of armor to move from `"reserve"` to the power shield armor per regeneration 'tick'. Default value is 5.

Example:

```json
{
    "monster_zombie": {
        "power_shield": {
            "armor": 100,
            "absorption": 0.8,
            "reserve": 100,
            "render_impact_debris": false,
            "render_impact_particles": true,
            "recharge": {
                "delay_after_hurt": 2.0,
                "interval": 0.5,
                "armor_per_update": 5
            }
        },
        "visuals": {
            "PowerShield.Render": {
                "color": [200, 200, 0]
            }
        }
    }
}
```

### cloaking

Cloaking ability (invisibility) for monsters. This makes a monster translucent under certain (configurable) conditions, similar to [monster_human_assassin]({{< ref monster_human_assassin >}}).

Technically the cloaking can make monster more visible than in the "uncloaked" state - this is up to the cloaking properties and the initial monster's render parameters. You may think of cloaking as a second visibility setting.

Properties:

* `"ability"` - a [skill based boolean value](#skill-based-boolean-value). `1` or `true` values mean the monster can use cloaking. This allows to make this ability dependent on the difficulty level. Set it just to `true` in case you want the ability to be available on any difficulty level. Note: [monster_human_assassin]({{< ref monster_human_assassin >}}) has its own skill variable to control the cloaking ability.
* `"opacity"` - the opacity when cloaked. This is a [skill based value](#skill-based-value). Should be a value between 0 and 255. Default value is 20.
* `"cloak_speed"` - speed of the opacity change per 0.1 seconds. Default value is 50. To make the cloaking appear instant use some high value like 255.
* `"uncloak_speed"` - speed of the opacity change per 0.1 seconds when uncloaking. This is optional. If not defined, the same value as in `"cloak_speed"` is used.
* `"uncloak_when"` - array of conditions (see below). If any condition is met the monster starts uncloaking (otherwise the monster stays cloaked).
* `"cloak_when"` - array of conditions which (see below). If any condition is met the monster starts cloaking (otherwise the monster stays uncloaked). Can't be defined together with `"uncloak_when"`.

Possible conditions for `"uncloak_when"` and `"cloak_when"`:

* `"moving"` - the monster is moving, i.e. walkin or running If it's a flying or swimming monster, it checks for non-zero velocity.
* `"standing"` - the monster isn't moving on its own (but the ground monster still can have velocity due to the external force).
* `"attacking"` - the monster is in the melee or range attack sequence.
* `"reloading"` - the monste is playing the reload sequence.
* `"not_on_ground"` - the monster isn't on ground.
* `"on_ground"` - the monster is on ground.
* `"has_no_enemy"` - the monster has no enemy.
* `"has_enemy"` - the monster has enemy.
* `"taking_damage"` - the monster took damage recently.
* `"hopping"` - the ground monster is not on ground and has velocity (e.g. a leaping headcrab or a jumping assassin).

By default `"uncloak_when"` is used with the following conditions: `"moving"`, `"has_no_enemy"`, `"hopping"` (this set of conditions is used by female assassin in Half-Life).

{{% hint info %}}
No matter the conditions, the monster always uncloak on dying.
{{% /hint %}}

When monster is uncloaked and starts cloaking it plays the [Cloaking.Start]({{< ref "soundscripts/#cloaking-soundscripts" >}}) soundscript (except for [monster_human_assassin]({{< ref monster_human_assassin >}}) who has its own cloaking soundscript).

{{% details title="Example" %}}
In this example we make the templates for zombie and headcrab:

* Zombies cloak when they're moving and stay uncloaked otherwise. The template also defines the **Cloaking.Start** soundscript with custom properties.
* Headcrabs are cloaked on the hard difficulty by default and uncloak on jump.

```json
{
    "zombie_stealth": {
        "cloaking": {
            "ability": true,
            "opacity": [100, 100, 50],
            "cloak_when": ["moving"],
            "cloak_speed": 130
        },
        "soundscripts": {
            "Cloaking.Start": {
                "waves": ["debris/beamstart1.wav"],
                "volume": 0.4
            }
        }
    },
    "headcrab_stealth": {
        "cloaking": {
            "ability": [false, false, true],
            "opacity": 50,
            "uncloak_when": ["hopping"]
        }
    }
}
```
{{% /details %}}

### jumping

Jumping ability for monsters. Monsters can use jumps when chasing an enemy or when following the ally player.

Properties:

* `"ability"` - a [skill based boolean value](#skill-based-boolean-value). `1` or `true` values mean the monster can use jumping. This allows to make this ability dependent on the difficulty level. Set it just to `true` in case you want the ability to be available on any difficulty level. Currently the only monster who can use jumping ability by default is [monster_human_assassin]({{< ref monster_human_assassin >}}) (on all difficulty levels).
* `"max_distance"` - maximum horizontal distance the monster can travel by a single jump. Default value is 360.
* `"max_height"` - maximum height the monster can reach with a jump. Default value is 160.
* `"start_sequence"` - the name of the jump animation sequence to use. Ideally the animation shouldn't displace the model (in the editor it should look like the monster is playing the jump animation while staying in the same place). The animation definitely should not include forward/backward/side motion. If this is not defined the monster will play its idle animation or its default jump animation (currently only [monster_human_assassin]({{< ref monster_human_assassin >}}) uses jump animation by default).
* `"animation_event"` - the id of animation event that applies the pre-calculated jump velocity to the monster. This must be a unique animation event id that is not used by a monster for any other purpose. This event must be defined on the sequence referenced by `"start_sequence"` property.
* `"start_frame_fraction"` - a fraction of animation where to apply the pre-calculated jump velocity to the monster. This must be the value between 0 and 1. This is an alternative to `"animation_event"` (these properties can't be defined together), for cases when editing the model events is not an option.
* `"up_sequence"` - an optional animation sequence to play after the `"start_sequence"` has finished and the monster's vertical velocity is still positive (i.e. monster still goes up). Depending on the duration of the jump starting animation and the maximum height the monster can jump to this sequence may never play. This can be a looped animation. The [monster_human_assassin]({{< ref monster_human_assassin >}}) has it set to `"fly_up"` by default.
* `"down_sequence"` - an optional animation sequence to play after the `"start_sequence"` has finished (or after `"up_sequence"` if it had a chance to play). Depending on the duration of the previous animation and the maximum height the monster can jump to this sequence may never play. This can be a looped animation. The [monster_human_assassin]({{< ref monster_human_assassin >}}) has it set to `"fly_down"` by default.

{{% details title="Example" %}}

In this example we set the jumping ability for [monster_alien_slave]({{< ref monster_alien_slave >}}) and [monster_houndeye]({{< ref monster_houndeye >}}) on all difficulties.

{{% hint warning %}}
The `jump` animation in the default **models/islave.mdl** features some horizontal motion by itself, so this sequence serves here just as an example.
{{% /hint %}}

```json
{
    "monster_alien_slave": {
        "jumping": {
            "ability": true,
            "start_sequence": "jump",
            "start_frame_fraction": 0.25
        }
    },
    "monster_houndeye": {
        "jumping": {
            "ability": true,
            "start_sequence": "madidle2",
            "start_frame_fraction": 0.1
        }
    }
}
```

{{% /details %}}

### npc_behavior

A set of properties related to the monster's behaviors.

#### chase_enemy_failed

What monster should do if couldn't chase the enemy (e.g. due to obstruction). Possible values:

* `"fail"` - just stay in place for a while, waiting when for opportunity to attack.
* `"retreat"` - try to find cover/retreat from the enemy.
* `"wander"` - roam on nodes. If there're no nodes nearby the monster will go to the left or to the right side.
* `"retreat_or_wander"` - first try to find a retreat spot, then just wander.

By default some monsters use `"fail"` (zombies, bullsquids, gonomes) and some monsters use `"retreat"` (human NPCs, vortigaunts, alien grunts, gargs, houndeyes, shock troopers, pit drones, voltigores).

{{% details title="Example" %}}
```json
{
    "monster_zombie": {
        "npc_behavior": {
            "chase_enemy_failed": "wander"
        }
    }
}
```
{{% /details %}}

#### investigate_sounds

A boolean - whether the monster should investigate combat sounds while in non-combat state. If set to `true`, the monster will try going to the source of the combat sound (gunshot, melee hit, etc.). After arriving the monster will stay in place for 10 seconds and then return to the former position. In original Half-Life only [monster_human_assassin]({{< ref monster_human_assassin >}}) expresses this behavior. Set it to false for `monster_human_assassin` to suppress sound investigation behavior.

{{% details title="Example" %}}
```json
{
    "monster_barney": {
        "npc_behavior": {
            "investigate_sounds": true
        }
    },
    "monster_human_assassin": {
        "npc_behavior": {
            "investigate_sounds": false
        }
    }
}
```
{{% /details %}}

#### player_can_interact

A boolean - whether the player can press '+use' on the monster (if the monster is ally and able to accept interaction at all, see [following monsters]({{< ref "monsters/#following-monsters-features" >}})). This is `true` by default. Set to `false` to disallow monster answering the follow requests - this is useful if you want to make a monster ally but not following the player. This also prevents a monster from speaking their 'decline' voicelines on attempt to use them. The monster still can be made to follow the player via the [scripted_following]({{< ref scripted_following >}}) entity.

{{% hint info %}}
Same effect can be achieved for a specific monster instance via the `Followage policy` parameter.
{{% /hint %}}

{{% details title="Example" %}}
```json
{
    "monster_zombie": {
        "npc_behavior": {
            "player_can_interact": false
        }
    }
}
```
{{% /details %}}

#### cover_from_danger

A boolean - whether the monster should try to find a cover from danger (like grenades about to explode). By default all talking monsters (like barneys, opfor human grunts, etc.), alien grunts, alien slaves, human grunts, assassins (both male and female) and shock troopers can cover from danger.

Note that this won't work if the monster doesn't regard the danger sounds at all. This can be configured via the [soundmask](#soundmask) property.

{{% details title="Example" %}}
```json
{
    "monster_zombie": {
        "npc_behavior": {
            "cover_from_danger": true
        },
        "soundmask": {
            "sounds": ["danger"],
            "op": "add"
        }
    }
}
```

In this example we let zombies flee from danger sounds. We add the danger sound to the list of sounds the monster can regard. Note that in practice it doesn't make sense for zombies to flee from danger as they're not fast enough anyway.
{{% /details %}}

#### fall_off_ledges

A boolean - whether the monster can fall off the ledges. If not defined, the behavior depends on the `npc_fall_off_ledges` cvar value.

{{% details title="Example" %}}
```json
{
    "monster_zombie": {
        "npc_behavior": {
            "fall_off_ledges": true
        }
    },
    "monster_scientist": {
        "npc_behavior": {
            "fall_off_ledges": false
        }
    }
}
```

Here we explicitly define that `monster_zombie` can fall off ledges while `monster_scientist` can't - independent of the `npc_fall_off_ledges` cvar value.
{{% /details %}}

#### on_follow_fail

What to do when the following monster couldn't build a path to the player. Possible values:

* `"retry"` - fail and retry again later. This is default for most monsters.
* `"stop"` - stop trying and say the stop sentence (like `SC_STOP` or `BA_STOP`). In base Half-Life this was used by scientists by default (in Featureful SDK they used regular 'retry' behavior).
* `"try_nearest_node"` - try building route to the node nearest to the player.

{{% details title="Example" %}}
```json
{
    "monster_cleansuit_scientist": {
        "npc_behavior": {
            "on_follow_fail": "try_nearest_node"
        }
    },
    "monster_barney": {
        "npc_behavior": {
            "on_follow_fail": "stop"
        }
    }
}
```
{{% /details %}}

Individual monster instances can override this behavior via the `Follow fail policy` parameter.

### soundmask

Configuring the monster's soundmask - the set of sounds the monster can hear (and react to). See [AI sounds]({{< ref "ai-sound" >}}) for more information.

This property can be defined in two forms: array and object.

In the array form it just lists the sound types. See [ai_sound_type](#ai_sound_type) for possible types. Setting an empty array will make a monster deaf.

In the object form it should define the sound types array in the `"sounds"` property and the operation which decides what to do with the said mask:

* `"replace"` - fully replace the soundmask with the provided list (this is the default).
* `"add"` - add sound types to the default monster's sound list.
* `"remove"` - remove sound types from the default monster's sound list.

```json
{
    "monster_zombie": {
        "soundmask": {
            "sounds": ["danger"],
            "op": "add"
        }
    },
    "monster_zombie_barney": {
        "soundmask": ["combat", "player"]
    }
}
```

## Inheriting templates

Entity templates can be derived from another entity template. Let's say you defined a custom template for a vortigaunt (`monster_alien_slave`), with different visuals, for example. And now you want to define more templates for vortigaunts with the same custom visuals and some additional changes (e.g. a different model or even more custom visuals). Without inheritance you would need to copy the defined properties into the new template and then extend the template with new properties. This is far from ideal, as in case you wanted to change some property value, you would have to go through all the templates and change the value in each instance. This is where the template inheritance comes in handy.

The inheritance is done via `"inherits"` property with value set to the template name which is used as a base. The derived entity template inherits everything from the base allowing to extend upon it. The derived template can be used as a base for another template (e.g. A -> B -> C), but loops (A -> B -> A) are prohibited.

Example:

```json
{
    "monster_alien_slave": {
        "visuals": {
            "Vortigaunt.ZapBeamColor": {
                "color": [255, 96, 180]
            }
        }
    },
    "custom_vort": {
        "inherits": "monster_alien_slave",
        "own_visual": {
            "model": "models/custom_vort.mdl"
        }
    },
    "custom_vort2": {
        "inherits": "custom_vort",
        "visuals": {
            "Vortigaunt.ArmBeamColor": {
                "color": [128, 16, 96]
            }
        }
    }
}
```

In this example the template `custom_vort2` inherits both `own_visual` from `custom_vort` and `visuals` from the `monster_alien_slave`, extending the latter with its own visuals.

{{% hint info %}}
Some properties can't be extended via the entity template inheritance. E.g. [take_damage](#take_damage) and [trace_attack](#trace_attack) are either inherited as is or they are getting replaced completely if they are defined in the derived template.
{{% /hint %}}

## Types

### skill based value

The value can be:

* A singular number - the same value will be used on all difficulties.
* A [range]({{< ref "JSON/#range" >}}).
* An array of three numbers - values for easy, medium and hard difficulties.
* An array of three [ranges]({{< ref "JSON/#range" >}}) - for easy, medium and hard difficulties.
* A string - the name of a skill variable (with or without `sk_` prefix).

### skill based boolean value

The value can be:

* A singular boolean (`false` or `true`) or an integer in range `[0, 1]`.
* An array of three booleans or integers in range `[0, 1]` - values for easy, medium and hard difficulties.
* A string - the name of a skill variable (with or without `sk_` prefix).

### damage_info

This type describes the damage data. It consists of the following properties:

* `"damage"` - the amount of damage. This is a [skill based value](#skill-based-value).
* `"type"` - [damage type](#damage_type).
* `"type_policy"` - how to apply the damage types defined in `"type"` property.
    - `"replace"` - set the types from the `"type"` property only. Remove the types defined by default or inherited from the base template.
    - `"add"` - add types to the default or inherited ones. This is default value.
* `"nonlethal"` - a boolean that marks damage as non lethal. It can do damage, but can't kill a target.
* `"ignore_armor"` - a boolean that makes damage to ignore armor (currently only players have armor).
* `"ignore_powershield"` - a boolean that makes damage to ignore [power shields](#power_shield).
* `"no_blood"` - if set to `true`, this damage can't make the target bleed.
* `"gib"` - whether damage is set to force gibbing. Possible values:
    - `"always"` - always gib.
    - `"never"` - never gib.
    - `"normal"` - gib if damage is significantly higher than the target's health at the moment of hit.
* `"timed_nonlethal"` - whether the time-based damage (e.g. from poison) is non lethal. It can do damage, but can't kill.
* `"timed_ignore_armor"` - whether the time-based damage (e.g. from poison) ignores armor.

### damage_type

A single string or an array of strings describing the damage types. Supports following values:
- `"generic"`
- `"crush"` (being crushed by door, train, etc.)
- `"bullet"` (bullet-based firearms)
- `"slash"` (monster's melee attack)
- `"burn"` (fire, [monster_gargantua]({{< ref monster_gargantua >}}) flames)
- `"freeze"`
- `"blast"` (explosion, e.g. from grenades, [env_explosion]({{< ref env_explosion >}}), etc.)
- `"club"` (player's melee weapon)
- `"shock"` (electricity, e.g. [monster_alien_slave]({{< ref monster_alien_slave >}}) electro attack, [shock_beam]({{< ref shock_beam >}}) projectile, etc.).
- `"sonic"` (houndeye sonic wave)
- `"energybeam"`([monster_alien_controller]({{< ref monster_alien_controller >}}) zap ball, [weapon_egon]({{< ref weapon_egon >}}), etc.)
- `"paralyze"`
- `"nervegas"`
- `"poison"`
- `"radiation"`
- `"acid"` ([Big Momma's projectile]({{< ref bmortar >}}))
- `"slowburn"`
- `"slowfreeze"`

### entity_filter

Set of conditions to filter entities by. When matching against the filter, some entity acts as an *initiator*, which allows to compare some parameters of the entity that is being filtered to the parameters of the initiator. E.g. `"attacker"` and `"inflictor"` filters in [take_damage](#take_damage) and [trace_attack](#trace_attack) have the entity that is taking damage as an initiator.

* `"classname"` - a single string or array of strings to match the entity's classname against. Special value `"same"` means "same classname as initiator". E.g. `["same", "monster_zombie"]` means 'the classname of the filtered entity must be either the same as initiator's classname or equals to `monster_zombie`'.
* `"ent_template"` - a single string or array of strings to match the entity's template against. Special value `"same"` means "same entity template as initiator". Use `""` (empty string) if you want to check for entities without an entity template.
* `"classify"` - a single string or array of strings to match the entity's relationship classification against. Special value `"same"` means "same classification as initiator". See [classify](#classify) for the possible values.
* `"is_combat_character"` - a boolean. Whether the entity is capable of participating in classification relationships, i.e. a monster or a player.
* `"life_state"` - a life state of the filtered entity. Can be a single entry or an array of entries.
    - `"alive"` - entity is alive.
    - `"dying"` - entity is dying (e.g. monster in the death animation).
    - `"dead"` - entity is dead (e.g. monster's corpse lying on ground after the death animation is over).
    - Combination `["alive", "dying"]` means still alive or currently dying.
    - Combination `["dying", "dead"]` means 'not alive'.
* `"body_filter"` - an array of entity body values to test for. Each item can be either integer or an object. If it's an integer the filter checks if the current entity's absolute body value equals to this value. If it's the object it can have the following properties:
    - `"bodygroup"` - the body group number to check. E.g. human grunts use bodygroup 1 as a head group.
    - `"submodel"` - the current value of the specified body group.
    - Both properties are required.
* `"negate"` - a boolean. Whether to change the filter result to opposite (a logical *Not* applied to the filter result).

All properties are optional. All checks are joined by logical *And* to evaluate the filter result.

### hitgroup

Standard hitgroup names used by various objects:

* `"generic"` (0)
* `"head"` (1)
* `"chest"` (2)
* `"stomach"` (3)
* `"left arm"` (4)
* `"right arm"` (5)
* `"left leg"` (6)
* `"right leg"` (7)

Custom hitgroups must be referred by a number (e.g. armor hitgroup is usually implemented via hitgroup 10).

See also: [Hitgroups]({{< ref hitgroups >}}).

### radius_damage_info

The object used for radius damage attacks. Has the following properties:

* `"damage_info"` - [damage info](#damage_info)
* `"radius"` - the radius of effect. This is a [skill based value](#skill-based-value). If not defined, the resulting radius depends on the damage from [damage info](#damage_info).

### tracer_color

The tracer particles support only a handful of colors defined by the renderer in the engine. Possible values:

* `"none"` - no tracer
* `"white"`
* `"red"`
* `"green"`
* `"blue"`
* `"default"` - default color for bullet tracers (depends on the `tracerred`, `tracergreen` and `tracerblue` console variables).
* `"golden"` or `"yellow"`
* `"orange"`
* `"purple"`

### ai_sound_type

The list of AI sound types:

* `"danger"`
* `"combat"`
* `"world"`
* `"player"`
* `"carcass"`
* `"meat"`
* `"garbage"`

See also: [AI sounds]({{< ref "ai-sound" >}})
