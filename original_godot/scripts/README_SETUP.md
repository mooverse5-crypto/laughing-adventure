# Kawaii Manor OpenXR starter

## Open in Godot
1. Install Godot 4.3 or newer with Android export templates.
2. Open this folder (`project.godot`) in Godot.
3. In Project > Project Settings > Plugins, enable the built-in OpenXR plugin if your Godot distribution lists it. Check XR > OpenXR settings and the Android loader/runtime settings for your headset.
4. Run on a supported OpenXR headset. Desktop preview without a headset is not a VR simulation.

## Android APK export
Install Android Studio / Android SDK, platform tools, build-tools, and a compatible JDK. In Godot Editor > Editor Settings > Export > Android, set the SDK and JDK paths. Install the Android export templates matching your Godot version. Add an Android export preset, set package name, arm64-v8a, and enable the OpenXR loader / XR features supported by your headset. Then Project > Export > Android > Export Project to APK.

The supplied zip is a Godot source project, not a compiled APK. An APK cannot be guaranteed without the target headset, matching Godot export templates, Android SDK/JDK, and device-specific OpenXR validation.

## Included
- Original pink chimp and pink manor GLB assets
- Three stacked manor shells as a prototype three-storey layout
- Atmospheric dusk sky, volumetric fog, dead folded trees, mushrooms, fireflies and floating dust
- OpenXR origin, headset camera, left/right tracked controllers
- Gorilla-style arm-motion locomotion scaffold (not yet production collision/hand physics)
- Original illusion kit scripts copied into `illusion_kit/`

## Important prototype notes
The uploaded chimp is instanced as the VR avatar preview. It is not yet a networked multiplayer avatar, and no full hand-contact physics, voice, save system, or multiplayer server is included. The model's fur is not procedurally generated; the puffy silhouette is preserved and can be enhanced with a fur shader/mesh pass. The mansion copies are vertically stacked shells; add stairwells, per-floor interiors, navigation and safety rails before release.
