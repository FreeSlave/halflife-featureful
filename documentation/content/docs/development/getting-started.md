---
weight: 2
title: "Getting started"
---

# {{% param "title" %}}

So, you want to create a new mod or port an existing one using Featureful SDK.

## Download the mod sample and prepare your mod directory

1. Download the mod sample from the [Releases](https://github.com/FreeSlave/halflife-featureful/releases) (look for the associated halflife_featureful zip asset). Install it as you would any other Half-Life mod: extract the archive into your Half-Life directory, so the **featureful** directory becomes a subdirectory of it.
2. Create a directory for your own mod (if you haven't done that yet). See also: [TWHL article on setting up a mod](https://twhl.info/wiki/page/Tutorial:_Setting_up_a_Mod:_Part_1_-_Mod_directory_and_liblist.gam_(Steam))
3. Copy **cl_dlls/**, **dlls/**, and **delta.lst** from the **featureful** directory to your mod directory. You can also copy **events/** and **features/** if needed. The **templates/** directory is optional as well; it contains mostly example configuration files that you don't for a basic setup.
4. Copy **liblist.gam** and chane its `game` value to a different name. If you have previously created liblist.gam in your mod directory, make sure `gamedll` refers to `dlls/hl.dll`.
5. Alternatively, instead of following steps 2 and 3, you can simply rename the **featureful** directory and then edit **liblist.gam**. Note that the sample mod includes some resources and configuration files you may not need, so it's better to start with your own mod directory and then copy only necessary things.
6. In your mod directory go to the **features/** subdirectory and start adjusting features as described below.

{{% hint warning %}}
**DO NOT** develop your mod in the **featureful** directory. Choose a different name for your mod directory. This will protect your files from being overwritten when you install a new version of the sample mod. You can experiment and test things in the sample mod, but don't use it as the main workspace for your own mod.
{{% /hint %}}

## Feature configuration

One of the main advantages of Featureful SDK is that it can be configured through a set of configuration files.

You can configure various aspects of the game by editing the configuration files in **features/** directory. For example, you can change the default HUD color or switch the suit's light source from flashlight to night vision goggles. See [Feature configuration]({{< ref "configuration" >}}) for information about the files formats.

## Enabling custom weapons

Decide which of the available weapons you want to include in your mod. Then copy the resources required by these weapons into your mod directory, either from the mod sample or from other sources (for example, the gearbox/ directory). The resources vary depending on the weapon and usually include:

* Models (`v_`, `p_` and `w_`)
* HUD sprites and the .txt file describing the weapon hud (e.g. weapon_eagle.txt)
* Projectile sprites and models (for some weapons, e.g. shock rifle, spore launcher)
* Sounds
* An `events/*.sc` file (currently required by the displacer, medkit and penguin).
* Additional skill variables in **skill.cfg**.

Open **features/featureful_weapons.cfg** in your mod directory and configure the list of enabled custom weapons.

{{% details "The list of all available non-standard weapons" %}}
```
pipewrench
knife
medkit
grapple
eagle
m249
displacer
sniperrifle
sporelauncher
shockrifle
penguin
uzi
minigun
nailgun
grenadelauncher

camera
radio

melee
pistol
pistol2
smg
smg2
rifle
rifle2
shotgun2
sniperrifle2
```
{{% /details %}}

## Enabling custom monsters

All non-standard monsters are always enabled. They will spawn if they're placed on the map.

{{% hint info %}}
Earlier Featureful SDK versions (before 2026-10-08) included a mechanism for enabling only selected monsters through features/featureful_monsters.cfg, but this mechanism was deemed unnecessary and removed.
{{% /hint %}}

Non-standard monsters need new resources to be included in the mod directory:

* Models (the monster's model itself; sometimes gibs and projectiles)
* Sounds
* Sprites (visual effects related to the monster)
* Additional skill cvars in skill.cfg
* Some monsters require additional entries in the `sound/sentences.txt`. E.g. Otis requires sentences with `OT_` prefix.

## Configuring server-side features

You can edit some server-side features via **features/featureful_server.cfg**. The file included with the sample mod contains comments describing the available features, so we won't explain each one in detail here.

There's also a **features/featureful_exec.cfg** file, which is executed by the engine and must use the standard `.cfg` format (like server.cfg). In this file you can set some cvars to values specific for your mod for features that are currently implemented as cvars only (e.g. `pushablemode` cvar).

See the [recommendations]({{< ref "configuration.md/#recommendations" >}}) section for additional advice on configuring your mod.

## Configuring client-side features

You can edit some client-side features via **features/featureful_client.cfg**. The file included with the sample mod contains comments describing the available features, so we won't explain each one in detail here.

## Further reading

* [Developing the mod]({{< ref developing-the-mod >}})
* [Feature configuration]({{< ref configuration >}})
* [Updating your mod]({{< ref updating-your-mod >}})
* [Shipping your mod]({{< ref shipping-your-mod >}})
