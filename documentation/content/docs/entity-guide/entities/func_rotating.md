---
bookHidden: true
bookToC: false
entityCategory: solid
---

# func_rotating

[TWHL](https://twhl.info/wiki/page/func_rotating)

### FGD

In most FGDs the volume parameter for `func_rotating` is defined with the `volume` internal name. However the entity implementation in Half-Life reads the `Volume` parameter (Capitalized).

The FGD distributed with the Featureful SDK fixes the entity definition in FGD, but due to how some level editors work they might show the value of old `volume` parameter as a value of the `Volume` parameter. So on already existing `func_rotating` entities you may need to toggle Smart Edit and edit the parameter manually manually.

### New parameters

* ![](/images/svencoop.png) `Obey Trigger Mode` - make `func_rotating` interpret the use-type when triggered (`On` is to spin up and rotate, `Off` is to spin down and stop). By default in Half-Life `func_rotating` ignores the input use-type.
