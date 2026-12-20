---
bookHidden: true
bookToC: false
---

# trigger_camera

[TWHL](https://twhl.info/wiki/page/trigger_camera)

### New parameters

* `Stop by player input` - allow player to press '+use' in order to stop watching at the camera.
    - The `Freeze Player` spawnflag prevents any player's input. You may use the [player_capabilities]({{< ref player_capabilities >}}) disabling the movement and jump on camera activation and enabling them again via the `Target when player stops using`.
    - Currently this allows to turn off the camera for all other players if `All Players` spawnflag is set. Don't rely on this behavior in multiplayer as it might change in future.
* ![](/images/svencoop.png) `Target when player starts using` - target to trigger when player starts using this camera. This passes the player as activator.
* ![](/images/svencoop.png) `Target when player stops using` - target to trigger when player stops using this camera. This passes the player as activator.
* ![](/images/svencoop.png) `Target when turned off` - fire a target when the camera gets turned off when either the hold time expires or the camera is turned off by a trigger or a player's input (if `Stop by player input` is enabled). This passes the camera as activator.
* ![](/images/svencoop.png) `Camera Rotation Speed` - configure camera rotation speed (default value is 40, like in base Half-Life). Ignored if `Instant Follow Turn` spawnflag is enabled.
* `Movement continuation` - what to do when the camera has a path and gets reactivated. This might be useful, especially with looped paths.
    - `Move to path start and continue` - move to the starting path corner first. This is the default behavior from Half-Life, but it might look weird: the camera will continue from the point it stopped at and move to the starting path corner again before restarting the path.
    - `Restart from initial position` - put camera back into its initial position. Does nothing if `Follow Player` spawnflag is set.
    - `Continue movement from last position` - continue moving from the point where the camera has stopped before.

### New spawnflags

* ![](/images/svencoop.png) `All Players` - all players will be affected by `trigger_camera`. While the camera is active the newly connected players will automatically acquire the camera view.
* ![](/images/svencoop.png) `Player Invulnerable` - make player invulnerable to attacks while they're using the camera.
* ![](/images/svencoop.png) `Ignore Hold Time` - ignore hold time, turn off only when re-triggered.
* ![](/images/svencoop.png) `Instant Move` - make the camera move from path to path without any movement smoothing.
* `Alive player only` - prevent camera activating on the dead player (which is possible in Half-Life).
* `Don't fire look target` - prevent firing the entity the camera looks at (we keep this weird behavior from Half-Life by default in order to maintain compatibility).
* `Don't slow down if not Freeze Player` - in Half-Life `trigger_camera` slows down its movement if `Freeze Player` spawnflag is not set. It's unknown why it's coded this way. Tick this flag to prevent such behavior.
* `Don't skip the first path corner` - in Half-Life `trigger_camera` actually skips moving to the first path corner path. Tick this flag to fix this behavior.
* `Instant Initial Turn` - instantly turn to the target on activation. By default camera starts at its angle (as it's set in the editor) and then gradually turns to the target. Set this spawnflag when such behavior is not desired.
* `Instant Follow Turn` - always look at target (while moving, etc.). By default camera gradually rotates to its target using the rotation speed. Set this spawnflag when such behavior is not desired.

### Bugfixes

* The camera view is getting restored when the saved game is loaded.
* When `trigger_camera` is removed from the map, the player gets their view reset and gains the control back (if `Freeze Player` was set).

### Notes

* If player gets across the level transition while the camera with `Freeze Player` spawnflag is active (e.g. if `trigger_changelevel` gets triggered) the player will stay frozen in the next level. To make sure the player doesn't stay frozen use [trigger_playerfreeze]({{< ref trigger_playerfreeze >}}) with 'Unfreeze' use type.
* If you want different players to use the camera in multiplayer independently, make sure the camera is called by a button with `On` use type. If it's `Toggle` and the camera was activated by someone previously, the other player will be turning off the camera for the rest of the players when he presses the same button.
