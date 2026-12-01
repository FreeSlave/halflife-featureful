---
bookHidden: true
bookToC: false
---

# ![](/images/spirit.png) motion_manager

Allows to sync a motion of one entity with another, using the [locus]({{< ref locus-system >}}) position parameters.

See [trigger_motion]({{< ref trigger_motion >}}) for one-time syncing.

See [Move with]({{< ref movewith >}}) for simpler syncing of entities' motion.

### Parameters

* `Target to affect [LE]` - target entity.
* `Position (blank = no change)` - sync with this position.
* `Facing (blank = no change)` - sync with this vector.

### Spawnflags

* `Start On` - activate on start of the level.

### Reaction to use-type

* `Off` stops the motion syncing.
* `Toggle` and `On` enable the motion syncing (TODO: this needs to be revisited).

### Bugfixes

* Spirit of Half-Life had bugs with `motion_manager` save-restore. This was fixed in Featureful SDK.
