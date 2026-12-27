---
weight: 9
title: "Updating your mod"
---

# Updating your mod

When a new version of Featureful SDK is released, you will usually want to update to it, as it may include important bug fixes and useful new features.

Starting in 2026, we distribute new versions in two forms:

* The full sample mod, with all assets and examples.
* The dev-only package which includes updated libraries and FGD.

Prefer downloading the dev-only package. Download the sample mod if you want to see examples of new features introduced in the release.

## Step 0: Use your own mod directory

{{% hint danger %}}
Don't use the **featureful** directory for developing your mod. There are several reasons for this.
{{% /hint %}}

You may have used the sample mod as a starting point for your own mod when you first adopted this SDK. Since then, however, you've probably added your own resources and modified configuration files. You don't want these files to get mixed up with those from a newly released sample mod.

## Step 1: Update important files

* If you downloaded the dev-only package, just unpack it to your mod directory.
* If you downloaded the sample mod, the most important things to copy into your own mod directory are the **dlls/** and **cl_dlls/** directories. They contain game libraries that implement all the new features.

## Step 2: Using new fgd

When mapping, make sure you use the updated FGD file (**halflife_featureful.fgd**) provided with either the dev-only package or the sample mod.

## Step 3: Applying new features

Read the release changelog to check for changes to configuration files and options. The changelog usually provides enough information about new configurable features, new configuration files, and deprecated or removed options.

If any of these changes affect features used by your mod, update your configuration accordingly.

{{% hint info %}}
If a release includes new configuration examples, they are available only in the full sample mod, not in the dev-only package.
{{% /hint %}}

When a new release introduces configurable features or configuration files, you don't need to merge changes into your existing Featureful SDK files or copy the new configuration files. The game library provides default values for all features, and all configuration files are optional. In fact, the mod can technically run without a **features/** directory at all.

## Notes

{{% hint info %}}
New versions of Half-Life Featureful are generally not compatible with save files created by previous versions. Therefore, you shouldn't expect old saves to work correctly. If your mod has already been released and you plan to update it to a new version of Half-Life Featureful, warn your users that their existing save files may no longer work.
{{% /hint %}}
