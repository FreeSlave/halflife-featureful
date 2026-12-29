# Compatibility

This page provides an overview on compatibility of Featureful SDK with existing mods and addons.

## Half-Life campaigns and fanmade mappacks

Primarily Featureful SDK aims to provide a base for the mods with their own campaign. But some users may want to port and run existing campaigns, that weren't made with Featureful SDK (for mod-mixing, etc.). The users may encounter some problems when running base Half-Life campaign, official addons and fanmade mappacks on Featureful SDK. The problems usually arise due to the change of the default behavior or due to presence of some entity spawnflags/parameters that didn't do anything in the original game but are now being interpreted by the Featureful SDK as custom logic. Here we document potential issues and the way to fix them.

### Entity setups

* The spawnflag `1024` on [scripted_sequence]({{< ref scripted_sequence >}}) is interpreted by Featureful SDK as `Auto-search (act as unnamed)`. This is known to cause problems on PS2 version of **t0a0** map.
* The spawnflag `512` on [func_breakable]({{< ref func_breakable >}}) and [func_pushable]({{< ref func_pushable >}}) is interpreted as `Show HUD Info` - remove the spawnflag from entity instance to avoid displaying the unwanted information.
* The spawnflag `2` on [func_train]({{< ref func_train >}}) is interpreted by Featureful SDK as `Origin on paths` (didn't have any effect in vanilla).
* The spawnflag `4` on [func_train]({{< ref func_train >}}) and [env_spritetrain]({{< ref env_spritetrain >}}) is interpreted by Featureful SDK as `Initially on` (didn't have any effect in vanilla).
* Lots of entities have the `model` and `health` parameters configurable. This may have unintended effects if, let's say, the mod started development as a SoHL mod where it used these parameters, but switched to Opposing Force at some point (examples: Miltary Duty, Half-Life: The Infected).
* The [trigger_playerfreeze]({{< ref trigger_playerfreeze >}}) is different from the one in Opposing Force. Edit the map to ensure the desired behavior.

### Behavioral changes

* If [monster_barney]({{< ref monster_barney >}}) dies by scripted death sequence he doesn't drop the gun in a base Half-Life. He does drop the gun in Featureful SDK. If that's a problem, set the `Don't Drop Gun/Equipment` spawnflag on the monster instance.
* [Sentry turrets]({{< ref monster_sentry >}}) now retract after 15 seconds of searching the enemy, like other turrets. In Half-Life they retract after 1 million seconds (essentially never). Use `sk_sentry_searchtime` skill variable to change this duration.
* Some [vortigaunt's]({{< ref monster_alien_slave >}}) and [bullsquid's]({{< ref monster_bullchicken >}}) new abilities are enabled by default - they can be disabled via the [skill.cfg]({{< ref skill-variables >}}).
* [Pitdrones]({{< ref monster_pitdrone >}}) can form squads. In Opposing Force they can't. This may affect their behavior since squad members share the enemy information with each other. This messes up the teleportation of some pitdrones in Opposing Force campaign. The pitdrones are teleported via scripted sequences there and these scripts don't have the `Override AI` spawnflag. So if pitdrone has an enemy (got it from another squad member), he doesn't get teleported. To fix it edit the scripted sequences on the map or configure [squad_capability]({{< ref "entity-templates/#squad_capability" >}}) for pitdrones via entity templates.
* [Cleansuit scientists]({{< ref monster_cleansuit_scientist >}}) don't have the code to change their skin depending on the selected head, unlike regular scientists. However, in Opposing Force they have the code copied from regular scientist. This may affect some Opposing Force mods that use a custom cleansuit scientist model.
* [Otis]({{< ref monster_otis >}}) in Opposing Force ignores the `Pre-provoked` (`suspicious`) paramter. In Featureful SDK Otis gets affected by this parameter, just like other ally monsters. This may be a problem in some custom maps for Opposing Force where this option was left to be set on Otis by accident.
* [npc_wait_trigger_duration]({{< ref "cvars/#npc" >}}) cvar is set to 0.2 however the base Half-Life and most addons behave like it's set to 2.0. This is known to change the behavior of shock trooper on the map **of1a5b** in Opposing Force and makes him do the scripted sequence with a wrong angle (actually the original Opposing Force has the same problem if you save-load at a certain time during this scene; it's a script setup problem). You may set `npc_wait_trigger_duration "2"` in the **features/featureful_exec.cfg** to ensure the vanilla behavior.
* `func_tanklaser`, `func_tankrocket` and `func_tankmortar` pass the player who control them as an attacker. That means the ally monsters may get angry at the player if he attacks them with controllable tanks (in vanilla npcs don't recognize player as an attacker in this case).

## ![](/images/opfor.png) Opposing Force

This SDK implements all singleplayer Opposing Force features:

* All Opposing Force monsters, weapons and singleplayer entities are implemented.
* Opfor nightvision is implemented.
* The Opposing Force campaign is fully playable (if SDK is configured right).
* Third-party mods may experience some quirks when running on this SDK due to small differences in entity implementations, but should work for the most part.
* CTF support is **not** implemented.
* Client and server are **not** interchangeable with ones from Opposing Force.

## ![](/images/bshift.png) Blue Shift

Blue Shift is fully playable. However if you want to run Blue Shift maps in your mod you need to convert them to regular bsp format with **BShiftBSPConverter** or some other tool.

## ![](/images/spirit.png) Spirit of Half-Life

The full compatibility is not planned. We mainly aim at support of Spirit 1.2, but some minor features from later versions are included. So far the sdk includes following Spirit features:

* [Locus system]({{< ref "locus-system" >}}) is implemented and some entities support it (check fgd).
* Some Spirit entities, parameters and flags are implemented. Look for ![](/images/spirit.png) Spirit markers on [entities]({{< ref "entity-guide" >}}).
* Move-with is implemented, but not in a Spirit of Half-Life fashion. This might work differently from SoHL.

Things that are **NOT** yet implemented:

* Aurora particle system is not implemented (you're free to contribute!).
* In Spirit almost any entity had a state and could be a master entity for something else. We still stick to only certain entities like `multisource`, `env_state` and some others having a master capability. See [Master-entities]({{< ref "master-entities" >}}).

## ![](/images/svencoop.png) Sven Co-op

This SDK implements a decent layer of compatibility with Sven Co-op 3.0, specifically:

* Most (but not all) of [entities]({{< ref entity-guide >}}) are implemented, including monsters and weapons. Many flags and parameters are implemented too (including those from more recent versions of SC).
* Reading [map .cfg]({{< ref map-config >}}) files is implemented, but some things must be adjusted for Sven Co-op, e.g. resetting the cvar values between map changes.

Sven Co-op 3.0 features that are missing:

* Model replacements for weapons.
* Support for map-specific skill configs.
* `weapon_uzi_akimbo`

## Conflicts

Some spawnflags from Spirit and Sven Co-op have the same value, but different meaning, thus can't be supported both at the same time.

|Entity|Flag value|![](/images/spirit.png) Flag in Spirit|![](/images/svencoop.png) Flag in Sven Co-op|Our implementation|
|------|----------|--------------|------------------|------------------|
|**func_ladder**|1|`Visible`|`Start Off`|![](/images/svencoop.png) `Start Off`|
|**func_pushable**|512|`Can't pull`|`Explosives only`|![](/images/svencoop.png) `Explosives only`|

There's a difference in default behavior of some entities.

|Entity|![](/images/spirit.png) Behavior in Spirit|![](/images/svencoop.png) Behavior in Sven Co-op|Our implementation|
|------|------------------|----------------------|------------------|
|**trigger_relay**|Forwards its activator to the target|Sends itself as activator, but has a flag to forward its activator|![](/images/svencoop.png) Same as in Sven Co-op|

## Duplication

Some features exist in Spirit of Half-Life and Sven Co-op, but they are implemented using different means. When possible, we support both ways and that leads to duplication.

|Entity|Feature|![](/images/spirit.png) Spirit implementation|![](/images/svencoop.png) Sven Co-op implemenetation|
|------|-------|--------------------------------------------|------------------------------------------------|
|**func_door**|Configuring door to behave like if it didn't have a name|`Force Touchable` flag|`Ignore Targetname` parameter|


Entity parameters that have the same meaning but different internal names (we support both):

|Entity|Parameter|![](/images/spirit.png) Name in Spirit|![](/images/svencoop.png) Name in Sven Co-op|
|------|---------|------------------|----------------------|
|**env_funnel**|Custom sprite|`netname`|`sprite`|
|**func_train**|Custom move sound|`custommovesnd`|`noise`|
|**func_train**|Custom stop sound|`customstopsnd`|`noise1`|
