---
title: "Featureful SDK Overview"
---

# Half-Life Featureful SDK

**Half-Life Featureful** is designed to serve as a foundation for classic Half-Life mod. This SDK provides entities from various mods and official addons, along with additional entity parameters, bugfixes and new monster abilities and behavioral changes. Half-Life Featureful is intended for modmakers without HLSDK programming experience who are looking for easy ways to bring more features to their mods.

Learn how to [base the mod on Featureful SDK]({{< ref "getting-started" >}}).

## Feature overview

* All Opposing Force monsters and weapons are implemented, along with other opfor-specific entities (excluding those related to CTF). Some Sven Co-op monsters are also included.
* Some Spirit of Half-Life features have been merged into the codebase, e.g. the [locus system]({{< ref locus-system >}}).
* The [Move with]({{< ref movewith >}}) system.
* Model-based [health]({{< ref item_healthcharger >}}) and [HEV]({{< ref item_recharge >}}) chargers, as well as [eye scanner]({{< ref item_eyescanner >}}) from PS2 version of Half-Life are implemented.
* Many new entities and additional parameters for standard Half-Life entities have been introduced. These include [timers]({{< ref trigger_timer >}}), trigger [randomizers]({{< ref trigger_random >}}), alternatives to `multisource` that can be used as [master entities]({{< ref master-entities >}}), and useful properties for [monstermaker]({{< ref monstermaker >}}), [scripted_sequence]({{< ref scripted_sequence >}}) and [scripted_sentence]({{< ref scripted_sentence >}}).
* Fine-grained configuration of various [monster behaviors and properties]({{< ref "monsters#new-common-features" >}}).
* Improvements to [monster]({{< ref monsters >}}) AI and new abilities for standard monsters.
* A lot of features and behavior aspects can be customized for your mod through [Feature configuration]({{< ref configuration >}}) files, without rebuilding the game libraries.
* A [soundscript]({{< ref soundscripts >}}) system, similar to the one in Source, allows to configure sounds used by monsters and other entities without changing the source code.
* A [visual]({{< ref visuals >}}) system that allows to configure models/sprites and rendering properties of certain visual effects without changing the source code.
* [Entity templates]({{< ref entity-templates >}}).
* [Player templates]({{< ref player-templates >}}).
* [Weapon templates]({{< ref weapon-templates >}}).
* Configurable [warpball effects]({{< ref warpball-templates >}}) for monstermakers.
* [Subtitles]({{< ref subtitles >}}) system.
* [Journal]({{< ref journal >}}) system for displaying objectives and other information.
* Simple [Message boxes]({{< ref "message-boxes" >}}).
* [Player inventory]({{< ref player-inventory >}}) system (for quest items).
* [HUD scaling]({{< ref "hud#hud-scaling" >}})
* Weather effects like [rain]({{< ref env_rain >}}) and [snow]({{< ref env_snow >}}).
* Support for the GoldSource (including old pre-SDL2 versions) and Xash3D-FWGS engines. Crossplatform support for Windows, Linux, and virtually any platform supported by Xash3D-FWGS, including Android.

## SDK usage in real projects

Half-Life Featureful is not just an SDK developed in isolation. It is the result of working on real-world mods.

### Released projects

* [Half-Life: Field Intensity](https://www.moddb.com/mods/field-intensity) uses the same codebase but versions before 1.6 were released before the feature configuration concept was introduced. In fact, Field Intensity is the reason this SDK exists. The Field Intensity 1.7 source code was released as a [branch](https://github.com/FreeSlave/halflife-featureful/tree/field_intensity_1.7) of this repository.
* [Half-Life: Induction](https://www.moddb.com/mods/half-life-induction) has used this codebase since version 1.3. The Induction source code was released as a [branch](https://github.com/FreeSlave/halflife-featureful/tree/induction) of this repository along with the release of version 1.4.
* [Christmas hikikomori](https://www.moddb.com/mods/christmas-hikikomori)
* [Janitorial Escapism](https://www.moddb.com/mods/janitorial-escapism)
* [The Tough Duty](https://www.moddb.com/mods/the-tough-duty)
* [A Million Acres, Yet to End](https://www.moddb.com/mods/a-million-acres-yet-to-end)
* [DEEP COVER: Black Operations](https://www.moddb.com/mods/half-life-deep-cover)

### Projects in development

* [Half-Life: Hard Duty](https://www.moddb.com/mods/hard-duty-second-edition) - demo available.
* [The Big Boned and The Curious](https://www.moddb.com/mods/the-big-boned-and-the-curious) - demo available.
* [Half-Life: Recovery](https://www.moddb.com/mods/half-life-recovery)
* [Half-Life: Military Duty - Operation Firestorm](https://www.moddb.com/mods/military-duty)
* [X - Conundrum](https://www.moddb.com/mods/x-conundrum) - demo available (the mod has since branched off and now uses its own game code).
* [Retrograde](https://www.moddb.com/mods/retrograde) (the mod has since branched off and now uses its own game code)
* [Half-Life: Isotope](https://www.moddb.com/mods/half-life-isotope) - demo available.
* [Half-Life: Resonance Aftershock](https://www.moddb.com/mods/half-life-resonance-aftershock) - demo available.
* [Half-Life: The Shotgun Manifesto](https://www.moddb.com/mods/half-life-the-shotgun-manifesto) - demo available.
* [Half-Life: Sleep-Deprived](https://www.moddb.com/mods/half-life-sleep-deprived) (the mod has since branched off and now uses its own game code)
* [Half-Life: Static Interference](https://www.moddb.com/mods/half-life-static-interference) - demo available.
* [Specific impulse](https://www.moddb.com/mods/specific-impulse) - demo available.
* [ULTRA-FORCE](https://www.moddb.com/mods/ultra-force) - demo available.
* [Waterline](https://www.moddb.com/mods/water-level) - demo available.

## Compatibility with other mods and addons

Throughout this documentation, we use the following icons to indicate that an entity, flag, parameter, cvar or some other feature is based on a feature from another mod or addon. These markers do not guarantee the full compatibility in terms of entity or cvar behavior. However modmakers can expect the marked feature to have a similar design and behave in a same way.

* ![](/images/opfor.png) - *Opposing Force* entity, parameter or cvar.
* ![](/images/bshift.png) - *Blue Shift* compatible entity or flag.
* ![](/images/decay.png) - Entities from *Decay* and PS2 version of Half-Life.
* ![](/images/svencoop.png) - *Sven Co-op* compatible (or implemented in similar fashion) entity, parameter, cvar or feature.
* ![](/images/spirit.png) - *Spirit of Half-Life* compatible flag, parameter or entity.
* ![](/images/alpha.png) - a feature or entity planned for Half-Life but cut from or left unimplemented in the retail version.
* ![](/images/cstrike.png) - entity, cvar or feature from *Counter Strike*.
* ![](/images/czeror.png) - entity or feature from *Condition Zero Deleted Scenes*.
* ![](/images/tfc.png) - weapon or feature from *Team Fortress Classic*.

See [compatibility]({{< ref "compatibility" >}}) for more detailed overview.

## FAQ

See [FAQ]({{< ref faq >}}).
