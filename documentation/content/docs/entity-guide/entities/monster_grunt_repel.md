---
bookHidden: true
bookToC: false
---

# monster_grunt_repel

[TWHL](https://twhl.info/wiki/page/monster_grunt_repel)

A rappeling [monster_human_grunt]({{< ref monster_human_grunt >}}).

### Changes

* Can forward a lot of parameters and spawnflags to the spawned grunt, including weapons.

Note: grunts with shotguns won't shoot while rappelling because the default animation is designed for the burst attack.

### New parameters

* `Spawn position [LP]` - a position to spawn a monster at. If it starts with `@` the repel entity will choose a random spot among ones with the same name (the rest of the string after `@`), also applying the chosen entity angles.

### New spawnflags

* `Repeatable` - set this flag to allow triggering the entity any number of times (spawning a grunt on each trigger). Note that unlike the [monstermaker]({{< ref monstermaker >}}) this entity doesn't do a book-keeping of the spawned monsters. You may want to set `Fade Corpses` flag to ensure the dead bodies won't spam the map.

### Visuals

* **NPC.Rope** - the rope sprite.
