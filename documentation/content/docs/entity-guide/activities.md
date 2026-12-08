---
title: "Activites"
---

https://the303.org/tutorials/gold_mdl_dynpc.htm#P2
https://twhl.info/wiki/page/Monsters_Programming_-_The_Concepts_of_Half-Life's_AI#Activities

# {{% param "title" %}}

[the303 guide](https://the303.org/tutorials/gold_mdl_dynpc.htm#P2)
[TWHL article](https://twhl.info/wiki/page/Monsters_Programming_-_The_Concepts_of_Half-Life's_AI#Activities)

Each sequence in a Half-Life model may have an associated activity. The activities are used by monster's AI to select the specific animation on a specific action. This approach has its some benefits:

* The monster may select a different animation each time the specific action is requested if the model has multiple sequences with such activity.
* The monsters can rely on searching the animation by activity, instead of searching by sequence name.

In the end, however, the way the activities are used fully depends on the monster's implementation. Special cases for each monster type are described on their respective documentation pages.
