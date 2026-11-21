# Local RmlUi slider geometry patch

The tested build includes the patch saved in `patches/rmlui-slider-geometry.patch`.
After initializing submodules, apply it once from the repository root:

```powershell
git -C src/ThirdParty/RmlUi apply ../../../patches/rmlui-slider-geometry.patch
```

Do not reapply it if the slider sources already contain these changes.
