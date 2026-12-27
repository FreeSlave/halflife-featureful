---
bookHidden: true
bookToC: false
---

# monster_scientist

[TWHL](https://twhl.info/wiki/page/monster_scientist)

### Changes

* Can heal allies, e.g. security guards or other scientists (in original Half-Life scientists healed only players).
* Healing now plays a medshot sound.
* Scientists now play a death sound instead of silently dying.
* Scientists now comment on smells (using `SC_SMELL` sentence group). This didn't work in original Half-Life.
* Unlike base Half-Life, scientist won't give up following the player once they couldn't find a path to the player. This behavior is still available via the `Follow fail policy` entity parameter or via [entity template configuration]({{< ref "entity-templates/#on_follow_fail" >}}).

### Skill variables

* **sk_scientist_health** - monster's health.
* **sk_scientist_heal** - the amount of healing per needle.
* **sk_scientist_heal_time** - delay before the scientist can heal again.

### Default classification

`Human Passive`

### Default display name

`Scientist`

### Soundscripts

* **Scientist.Pain** - pain sound.
* **Scientist.Die** - death sound. Derived from **Scientist.Pain**
* **Scientist.Heal** - medical shot sound.

### Special activities

* `ACT_CROUCHIDLE` - standing and scared.
* `ACT_ARM` - draw a needle.
* `ACT_DISARM` - put the needle away.
* `ACT_EXCITED` - idle has an enemy.
* `ACT_WALK_SCARED` - follow the player while being scared of nearby enemy.
* `ACT_RUN_SCARED` - follow the player while being scared of nearby enemy.
