---
weight: 3
title: "Developing the mod"
bookToC: false
---

# {{% param "title" %}}

Apart from [Feature configuration]({{< ref configuration >}}) developing a mod based on Featureful SDK is largely the same as developing a mod for the original Half-Life. You can use the same GoldSource tools that you would use for the base game.

{{% hint info %}}
Most tutorials about mapping and resource management for Half-Life are also applicable to Featureful SDK. General questions are usually covered by existing tutorials or can be discussed in community chats. We expect you to have at least some basic experience with Half-Life modding and mapping before trying Featureful SDK. Therefore, this documentation doesn't cover topics such as configuring level editors or compiling maps in detail. Plenty of other resources are available for these subjects.
{{% /hint %}}

## FGD

The FGD format differs slightly between level editors, so we provide several FGD files in both the sample mod and the dev-only package:

* **halflife_featureful.fgd** - FGD for [JACK](https://developer.valvesoftware.com/wiki/J.A.C.K.).
* **halflife_featureful-tb.fgd** - FGD for [Trenchbroom](https://developer.valvesoftware.com/wiki/TrenchBroom).
* **halflife_featureful-nr.fgd** - FGD for [NetRadiant-Custom](https://developer.valvesoftware.com/wiki/NetRadiant-Custom).

{{% hint warning %}}
**zhlt.fgd**, which is specific to the VHLT/ZHLT map compilers, is not distributed with Featureful SDK. Don't forget to add it to the FGD file list in your level editor!
{{% /hint %}}

## Recommendations

During development, it's recommended to launch your mod in developer mode. This allows you to see diagnostic messages displayed when the game or a level starts and during testing. These messages can help you identify problems with your mod's configuration and maps.

It's also recommended to launch the mod with cheats enabled so that all developer commands are available.

To launch the game in developer mode with cheats enabled, add `-dev +developer 2 +sv_cheats 1` to your mod launch options (either in the mod properties on Steam or in the desktop shortcut - depending on how you launch the mod).

## Developer console commands

Featureful SDK introduces some new console commands designed to aid the developer with debugging. Some require `sv_cheats` to be enabled.

* `buddha` - an alternative to `god`. The player can take damage, but their health never drop below 1 HP.
* `noclip_fast` - an alternative to `noclip` that allows the player to move much faster, similar to the behavior of `noclip` in Source.
* `fire` - trigger entity(-ies) by name (the first argument) or the entity in front of the player (if the argument is not provided). The special name `!cross` means the entity in front of the player. The second (optional) argument can be `on`, `off` or `set`. It determines the the type of input trigger. If the second argument is `set`, the third argument must be a number specifying the value to set (for example, the value of a `game_counter`). Note that the player is passed as an *activator*.
* `ent_remove` - remove one entity by entity index, targetname or classname. Same as in [Source](https://developer.valvesoftware.com/wiki/Ent_remove).
* `ent_remove_all` - remove all entities by the specified targetname or classname. Same as in [Source](https://developer.valvesoftware.com/wiki/Ent_remove_all).
* [global variables related commands]({{< ref "global-variables/#console-commands" >}})
* [Player inventory related commands]({{< ref "player-inventory/#developer-commands" >}})
* `entities_count` - print the current number of entities on the map to the console. Use it to see how close the map is to the entity limit.
* [Locus system related commands]({{< ref "locus-system/#console-commands" >}}).
* `calc_state` - report state of specified entity (On or Off). See [Master entities]({{< ref master-entities >}}).
* `dump_ammo_types` - report registered ammo types.
* `dump_ammo_types_client` - report ammo types as known to the client (should be the same as `dump_ammo_types`).
* `dump_materials` - report registered texture materials. See [Materials]({{< ref materials >}}).
* `dump_precached_models` and `dump_precached_sounds` - display the number and the list of precached models (including sprites and brush models) or sounds. These commands are useful for tracking the number of precached resources and checking which resources are being precached. Xash3D-FWGS has built-in `modellist` and `soundlist` commands serving the same purpose.
* `dump_soundscripts` - report soundscripts. See [soundscript debugging]({{< ref "soundscripts/#debugging" >}}).
* `dump_visuals` - report visuals. See [visuals debugging]({{< ref "visuals/#debugging" >}}).
* `get_skill` - report skill values. See [skill variables]({{< ref "skill-variables" >}}).
* `test_particles` - produce some particles. This is for ParticleMan testing.
* Various commands for [testing and debugging monsters]({{< ref "monsters/#debugging" >}}).
* `impulse 101` - gives all the enabled weapons to the player and some ammo for them. If the player doesn't have a suit it also gives them one. It won't play the suit's greeting sentence, which can become annoying when you use this command frequently.
* `point_contents` - print the contents type (empty, solid, water, etc.) at the specified coordinates. E.g. `point_contents 0 0 0` will print the contents type of the point at the world origin.
* `toggle_frozen` - toggle the "frozen" status on the player. See also: [trigger_playerfreeze]({{< ref trigger_playerfreeze >}}).
* `reset_screenfade` - cancel any current screenfade. See also: [env_fade]({{< ref env_fade >}}).
