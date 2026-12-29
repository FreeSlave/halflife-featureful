---
bookHidden: true
bookToC: false
---

# ![](/images/opfor.png) trigger_playerfreeze

Disables any player movement (including falling to gravity or being pushed), weapon attacks, the use input and flashlight control. Same effect as when player is frozen by [trigger_camera]({{< ref trigger_camera >}}).

Should be triggered again to let player regain control.

See [player_capabilities]({{< ref player_capabilities >}}) for more granular control over what player can or can't do.

{{% hint warning %}}
The "frozen" status is transferred between levels. Make sure the player doesn't end up in frozen state after changelevel unless it's a deliberate choice.
{{% /hint %}}

{{% hint info %}}
The "frozen" status can be enabled and disabled via the `toggle_frozen` command when cheats are enabled.
{{% /hint %}}

{{% hint warning %}}
The implementation differs from Opposing Force.
In Featureful SDK the `trigger_playerfreeze` acts depending on the current "frozen" status of the player and doesn't have its own state.
In Opposing Force the `trigger_playerfreeze` has its own state and the entity relies on it instead of the current "frozen" status of the player. This is however buggy in Opposing Force as this state is not a part of save-restore, so the entity doesn't work as expected after save-load.

`trigger_playerfreeze` is present in the SDK for a quite a long time already and it might have been used in the mods, so we're not changing its behavior to match the Opposing Force.
{{% /hint %}}

### New parameters

* `Use type` - how this entity interprets the input when getting trigged. By default it's always 'Toggle' (freeze or unfreeze player depending on the current state). 'Unfreeze' means the player will either be unfrozen or nothing happen if player is already unfrozen. 'Freeze' means the player will either be frozen or nothing happen if player is already frozen. The 'Copy input' makes the entity interpret the input type ('On' is to freeze the player, 'Off' is to unfreez, and 'Toggle' is to toggle the state).

### Reaction to use-type

Depends on the `Use type` parameter.
