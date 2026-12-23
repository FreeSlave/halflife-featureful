---
weight: 10
title: "Shipping your mod"
---

# Shipping your mod

So, you're ready to release a demo or the full version of your mod based on Featureful SDK. This article covers the things you should check before shipping your mod.

### Configuring liblist.gam

If your mod is single-player only, it's recommended to add the line `type "singleplayer_only"` to your **liblist.gam**. In this case the *Multiplayer* tab in options becomes hidden and *Advanced* settings tab takes its place.

See also: [liblist.gam on TWHL](https://twhl.info/wiki/page/liblist.gam)

### Advanced settings

Make sure to include the appropriate **user.scr** file in your release. This file defines the options displayed in the Advanced settings menu.

You can use the **user.scr** file from the sample mod as a starting point. If you've disabled any cvars through **features/featureful_client.cfg**, remove the corresponding entries from **user.scr**.

For example, if you disabled the `cl_flashlight_radius` cvar by setting `flashlight.radius.configurable` feature to `false`, you should also remove this option from the Advanced settings menu to avoid confusing users.

Make sure the default values in **user.scr** match those specified by the features in **features/featureful_client.cfg**. For example, if `weapon_wallpuff.enabled_by_default` is set to `true`, set the `cl_weapon_wallpuff` value in **user.scr** to 1.

{{% hint warning %}}
The entries in **user.scr** are getting updated with the user settings. So if you set anything to non-default values during development it will affect this file contents. We recommend to keep the separate "clean" instance of **user.scr** file with default settings somewhere else or under a different name. Before shipping the mod copy this "clean" version to the **<modfolder>/user.scr**.
{{% /hint %}}

See also: [settings.scr and user.scr on TWHL](https://twhl.info/wiki/page/settings.scr_and_user.scr)

### userconfig.cfg

**DO NOT** ship the custom **userconfig.cfg** with your mod unless you absolutely have to. This file is supposed to be edited by the user, not shipped with a mod.

Use **features/featureful_client.cfg** to set the default values for some custom client cvars. Use **features/featureful_exec.cfg** to set custom default values for server cvars. Use [player templates]({{< ref "player-templates" >}}) to change the default player traits like maximum speed.

### Exclude redundant files

Make sure your **config.cfg** doesn't get packaged into the mod archive. The config.cfg contains user settings such as volume, keyboard, sensitivity, etc.

Players have their own config.cfg file in the **valve/** folder - this configuration is used automatically if the mod folder lacks its own config.cfg. If you want to provide the default keybindings for commands that didn't exist in base Half-Life (and thus don't appear in user's valve/config.cfg), refer to [Default keys]({{< ref "default-keys" >}}).

There're also several auto-generated files that you might consider to exclude just to keep the archive cleaner, but if they're kept, they're not harmful:

* logos/remapped.bmp
* models/player/remapped.bmp
* buffer.dat
* custom.hpk
* tempdecal.wad
* voice_ban.dt
