---
title: "Hitgroups"
---

# {{% param "title" %}}

Hitboxes in a Half-Life model have an associated hitgroup - an integer number that denotes the body part this hitbox is related to. When a monster is getting hit with some directional attack (e.g. bullets) the shot lands on the specific hitbox. The associated hitgroup defines some details of the hit outcome.

## Standard hitgroups

Half-Life defines some standard hitgroups, supported by the common game logic:

* 0 - generic hitgroup.
* 1 - head.
* 2 - chest.
* 3 - stomach
* 4 - left arm
* 5 - right arm
* 6 - left leg
* 7 - right leg

Other values are for special use (e.g. helmets, armor vests) - the npc-specific game logic defines what they are.

{{% hint warning %}}
Some Opposing Force models lack proper hitgroups. When adding an npc model to your mod make sure the hitgroups on its model are properly set.
{{% /hint %}}

## Damage multiplier

When a certain hitgroup is getting hit, the incoming damage can be modified to simulate weakspots/critical hits or the armored parts.

By default Half-Life provides several damage multipliers in the form of skill variables:

* `sk_monster_head` - headshot damage multiplier.
* `sk_monster_chest` - chest.
* `sk_monster_stomach` - stomach.
* `sk_monster_arm` - left and right arms.
* `sk_monster_leg` - left and right legs.

Players have a separate set of skill variables for the same purposes:

* `sk_player_head`
* `sk_player_chest`
* `sk_player_stomach`
* `sk_player_arm`
* `sk_player_leg`

## Entity templates

In addition to damage multiplier skill variables the entity templates can define custom damage logic for hitgroups in [trace_attack]({{< ref "entity-templates/#trace_attack" >}}).

Also the entity template can define the custom [blood]({{< ref "entity-templates/#blood" >}}) color per hitgroup.

## Animations

The hitgroup may affect the selected [death activity]({{< ref "activities/#death" >}}) and [flinch activity]({{< ref "activities/#flinch" >}}).
