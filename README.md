# Extra Tooltips

This project adds read-only information to the construction and vehicle
purchase menus in Workers & Resources: Soviet Republic.

## Build

Build with Windows x64, CMake, and MSVC. The plugin uses TesmioLoader API 4
and targets TesmioLoader 0.4.6.

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
```

The DLL is `build/Release/ExtraTooltips.dll`. If you installed an earlier build manually, remove `ExtendedTooltips.dll` from the TesmioLoader plugins folder when you install the new DLL.

## Development status

The diagnostic build checks the rich building tooltip at RVA `0x7E9CC0`. If
Construction Market Estimate has already hooked this function, the plugin
checks that its jump points into that DLL and chains through it. The trace logs
the caller RVA, building-template pointer, and possible inline name strings.
It also logs unique game call sites for `C3D_PANEL2D::Draw` and
`C3D_LANGUAGE::GetString`. The current probe confirms live tooltip calls and
identifies building assets in the construction menu. The vehicle purchase
dialog uses a separate name and detail panel path. Its selected vehicle
template pointer still needs an in-game check. Build `0.8.0-dev` used an
incorrect vehicle panel signature and caused repeated autosaves during its
test. Do not use that build. Build `0.9.0-dev` removes that hook.

The implementation plan is in [IMPLEMENTATION-PLAN.md](IMPLEMENTATION-PLAN.md).

## License

Extra Tooltips uses the GNU General Public License, version 3 only
([GPL-3.0-only](LICENSE)).

