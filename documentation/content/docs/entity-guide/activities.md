---
title: "Activities"
bookToC: false
---

# {{% param "title" %}}

[the303 guide](https://the303.org/tutorials/gold_mdl_dynpc.htm#P2)

[TWHL article](https://twhl.info/wiki/page/Monsters_Programming_-_The_Concepts_of_Half-Life's_AI#Activities)

Each sequence in a Half-Life model may have an associated activity. The activities are used by monster's AI to select the specific animation on a specific action. This approach has its benefits:

* The monster may select a different animation each time the specific action is requested if the model has multiple sequences with such activity.
* The monsters can rely on searching the animation by activity, instead of searching by sequence name.

In the end, however, the way the activities are used fully depends on the monster's implementation. Special cases for each monster type are described on their respective documentation pages.

## Death

The death activity the monster selects when dying depends on some external factors.

* `ACT_DIE_HEADSHOT` - selected if the monster gets killed in the head [hitgroup]({{< ref hitgroups >}})
* `ACT_DIE_GUTSHOT` - selected if the monster gets killed in the stomach [hitgroup]({{< ref hitgroups >}})
* `ACT_DIEFORWARD` and `ACT_DIEBACKWARD` - selected depending on the attack direction, but only if there's a room in front of the monster or behind it.
* As a fallback the `ACT_DIESIMPLE` is selected. It it's missing in the model, the `ACT_DIE_GUTSHOT` are `ACT_DIE_HEADSHOT` are queried.
* `ACT_DIE_BACKSHOT` and `ACT_DIEVIOLENT` are currently not used.

## Flinch

The chosen flinch activity depends on the [hitgroup]({{< ref hitgroups >}}) it took damage to:

* `ACT_FLINCH_HEAD` - head.
* `ACT_FLINCH_STOMACH` - stomach.
* `ACT_FLINCH_LEFTARM` - left arm.
* `ACT_FLINCH_RIGHTARM` - right arm.
* `ACT_FLINCH_LEFTLEG` - left leg.
* `ACT_FLINCH_RIGHTLEG` - right leg.
* `ACT_SMALL_FLINCH` - a fallback, used if the sequence with the hitgroup-specific activity doesn't exist or some other hitgroup is hit.

If the flinch activity can't be found the monster won't flinch at all.
