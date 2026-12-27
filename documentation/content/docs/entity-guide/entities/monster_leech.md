---
bookHidden: true
bookToC: false
---

# monster_leech

[TWHL](https://twhl.info/wiki/page/monster_leech)

### Changes

* Leeches now can trigger targets on Death and Take Damage conditions.

### Skill variables

* **sk_leech_health** - monster's health.
* **sk_leech_dmg_bite** - bite damage.

### Default classification

`Alien Monster`

### Default display name

`Leech`

### Soundscripts

* **Leech.Attack** - attacking the enemy.
* **Leech.Alert** - alert sounds.
* **Leech.Pain** - pain sounds. Empty by default. Note: if **Leech.Die** is defined you probably won't ever hear a pain sound if leeches have a little health and die from one hit.
* **Leech.Die** - death sounds. Empty by default.

### Special activities

* `ACT_TWITCH` - twitch on ground.

### Animation events

* `1` - attack enemy.
