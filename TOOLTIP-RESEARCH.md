# Extra Tooltips research

## Game files and scope

The initial scan used game version **1.2.0.9**, Steam build **26898154**. It covered **1,333 vehicle scripts** and **1,094 building definitions** in the base game and installed content packs. These are file counts. They include variants and internal definitions. The tooltip scope is the building construction menu and the vehicle purchase menus. [Game update notes](https://steamcommunity.com/games/784150/announcements/detail/668383205706956889)

Paths in the tables are relative to `D:/SteamLibrary/steamapps/common/SovietRepublic/media_soviet`. Base vehicle scripts are in `vehicles`, `trains`, `airplanes`, `helicopters`, and `ships`. Base building definitions are in `buildings_types`. Packs use paths such as `dlc3/vehicles/<id>/script.ini` and `dlc5/buildings/<id>/building.ini`. [Official scripting documentation](https://wiki.hoodedhorse.com/Workers_Resources_Soviet_Republic/Scripting)

## Rail construction vehicles

| Example | Installed definition | Values for comparison |
| --- | --- | --- |
| UK-25 | `trains/russian_service_uk25_v2/script.ini` line 22, `$SKILL_CONSTRUCTION_RAIL_TRACK_LAYER 175 30 5` | Materials level 175, up to 30 workers, 5× worker effectiveness. It can lay the rails for electrified track. A different vehicle must install the catenary. |
| Br80 long | `dlc3/vehicles/russian_service_BR_weimar_long/script.ini` line 42, `$SKILL_CONSTRUCTION_RAIL_CRANE2 210 210 0.6` | Materials level 210, up to 210 workers, 0.6× worker effectiveness. The released Br80 is a rail crane. |
| EDK 300 | `trains/russian_service_edk300/script.ini` line 32, `$SKILL_CONSTRUCTION_RAIL_CRANE 70 50` | Materials level 70 and up to 50 workers. This token takes two values. Use the game's default effectiveness if a tooltip needs to show it. |
| KT1-56 | `trains/russian_service_tbm_kt1_56/script.ini` line 32, `$SKILL_CONSTRUCTION_RAIL_TUNNEL_BORING 260` | Boring level 260. The tunnel boring token has its own meaning. |

The first rail crane or track-layer value controls how much material the vehicle can take to a job. The rebalance author reported **up to 469 m per load for the UK-25** in the 1.1.0.20 rebalance. The installed file still has level 175. The distance for each track type on 1.2.0.9 still needs a check. The local `paths/pathtypes.ini` defines road geometry. [Official vehicle tokens](https://steamcommunity.com/sharedfiles/filedetails/?id=1861143159), [developer rebalance announcement](https://steamcommunity.com/app/784150/discussions/6/659341126368750813/), [rebalance measurements and released vehicle roles](https://steamcommunity.com/app/784150/discussions/0/603041689184030182/)

For a distance estimate, get the material requirement per metre for the selected track type and construction phase. Compare that with the quantities the train can load for the phase. If the train receives a fixed quantity of each material, use the shortest distance that any required material can cover. If the game uses a shared weight limit and loads the recipe in proportion, divide that limit by the total weight per metre. Measure which rule the game uses and where it rounds quantities. Compare long, straight sections of wood and concrete track with a fully stocked rail construction office. Use an electrified section to check the rail and catenary phases separately. The tooltip can then show an estimate per full load, with the track type beside it.

Resolve disassembled stock through `$TRAINBOX`. For example, `vehicles/service_trainset_agmu/script.ini` line 11 points to `russian_service_agmu`. The assembled train in `trains/russian_service_agmu/script.ini` has level 19 and room for 25 workers. Both scripts use name ID `5190`. A lookup by display name alone can select the wrong definition.

### Native material loading in 1.2.0.9

The installed executable reads the rail skill's materials level at RVA `0x15B3D2`. The loop at `0x15B3F0` sums the material amounts in the selected construction phase. At `0x15B462` it divides each material amount by that sum and multiplies the result by the materials level. The work loop at `0x17227A` and `0x1722F7` deducts each material in proportion to the phase recipe. This supports a distance estimate based on shared capacity divided by the total material cost per metre. The mapping from track types to phase recipes, the exact cost per metre, and the effect of partial loads are pending. The observed UK-25 result of about 465 m implies about 0.376 material units per metre if the train used all 175 units on the same phase.

EDK 300 comparison: **Passed** as a rough cross-check. The installed definition has materials level 70. The UK-25 result predicts `465 × 70 ÷ 175 = 186 m`. The user reported about 185 m. Track type, construction phase, and full-load conditions for both runs: **Pending**.

## Excavators

`$SKILL_GRAVELMINING` specifies the gravel quarry rating. `$SKILL_CONSTRUCTION_GROUNDWORKS` specifies the construction groundworks rating. Some excavators also have a separate bulldozing rating, `$SKILL_CONSTRUCTION_BULLDOZER`. [Official vehicle tokens](https://steamcommunity.com/sharedfiles/filedetails/?id=1861143159)

| Example | Gravel mining | Groundworks | Bulldozing | Installed file |
| --- | ---: | ---: | ---: | --- |
| T815 excavator | 27 | 15 | | `vehicles/service_exvacator_t815/script.ini` lines 15–16 |
| E10011 | 33 | 33 | | `vehicles/service_exvacator_e10011/script.ini` lines 30–31 |
| RB10 | 21 | 15 | 12 | `dlc3/vehicles/service_exvacator_RB10/script.ini` lines 14–16 |

Use the task name with each rating. Show bulldozing when the vehicle has that skill. A throughput estimate for the quarry would also need the quarry's output and deposit quality.

## Attraction cooldowns

`$ATTRACTIVE_TYPE_* <value>` sets the base cooldown for the attraction type after a qualifying visit. The visited building supplies the value. The cooldown follows the visitor across buildings of that type. `$ATTRACTIVE_USE_FORGOT_EVEN_MATCH` also applies the cooldown rules to visits that match the normal need, such as a culture visit to the Gallery of Art. Use **Base cooldown** as the label. The modding guide describes days, and player observations identify visitor cycles. Verify the timer on 1.2.0.9 before attaching a unit or converting it to calendar days. [Official building tokens](https://steamcommunity.com/sharedfiles/filedetails/?id=1885817861), [developer tourism description](https://www.sovietrepublic.net/competition), [player observations on attraction cycles](https://steamcommunity.com/sharedfiles/filedetails/?id=3146397536)

| Attraction | Type | Base value | Installed file |
| --- | --- | ---: | --- |
| Indoor pool | Pools and beaches | 4 | `buildings_types/co_swimmingpool.ini` line 9 |
| Ferris wheel | Rides | 7 | `buildings_types/co_ferris_wheel.ini` line 9 |
| Zoo | Zoos and aquariums | 10 | `buildings_types/co_zoo.ini` line 4 |
| Palace of Communism | Museum | 12 | `buildings_types/co_palace_of_communism.ini` line 5 |
| Museum of the Republic | Museum | 15 | `buildings_types/co_museum_of_republic.ini` line 5 |
| Gallery of Art | Gallery | 15 | `buildings_types/co_art_gallery.ini` lines 4 and 12 |
| Sight tower | Sight towers | 20 | `buildings_types/co_sight_tower.ini` line 5 |
| Observatory | Sight towers | 5 | `dlc5/buildings/observatory1/building.ini` line 13 |

The scan found 34 files with a type and cooldown token. Some also declare `$TYPE_SPORT`, for example `dlc3/buildings/sports_hall/building.ini`. Player reports identify sports halls where the attraction type does not replace a leisure need. Use the game's effective attraction type where possible. Check the indoor pool and a sports hall side by side before using the token alone. [Player observations on sports halls](https://steamcommunity.com/sharedfiles/filedetails/?id=3146397536)

## Other values for construction and purchase tooltips

| Player decision | Values in the installed definitions |
| --- | --- |
| Will a different site improve the attraction? | `$ATTRACTIVE_SCORE` gives the base score. Need-specific tokens can differ sharply. The Gallery of Art has a base score of 0.75 and a culture score of 3.35. `$ATTRACTIVE_FACTOR_*` identifies which buildings respond to scenery, nature, water, or pollution. Show those dependencies before placement. The final score needs a site. |
| Which waste sorting plant should I build? | `$WASTE_EXTRACTION` sets recovery by material. `waste_generalseparation.ini` lists 65% gravel, 87% steel, 85% aluminium, and 60% plastic. `waste_treatment_plant_v2.ini` sets 90% for plastic. |

### Waste components before construction

List the materials in each waste output stream. Use separate rows for mixed waste and hazardous waste when a building produces both. For example, a hazardous waste stream can contain construction waste. Show component names without percentages.

The installed `chemical_plant.ini` lists the production inputs, but it has no list of waste components. The game shows the composition of stored waste when the player hovers over the waste icon. A source for the same component list before construction is **pending**. Compare any candidate source with waste collected from one building. Keep waste from other buildings out of the sample. [Developer waste overview](https://www.sovietrepublic.net/post/report-for-the-community-61/) · [Waste composition display](https://wiki.hoodedhorse.com/Workers_Resources_Soviet_Republic/Waste_management#Waste)
| Which vehicle can do the job? | The vehicle scripts specify flatbed transport and whether another vehicle can or must be carried. They also give task ratings for harvesters and other equipment. Compare the current purchase tooltip first so the extension adds only new information. |

The named base building files in this table are in `buildings_types`. [Official building tokens](https://steamcommunity.com/sharedfiles/filedetails/?id=1885817861), [official vehicle tokens](https://steamcommunity.com/sharedfiles/filedetails/?id=1861143159)

## Storage loading and vehicle access

The [storage definition audit](STORAGE-AUDIT.md) lists every `$TYPE_STORAGE` definition found in Steam build **26953348** and the locally installed Workshop items. The counts refer to definitions. Some definitions share the same displayed name.

| Source | Definitions | Loading or unloading factor | Non-blocking station flag | Both |
| --- | ---: | ---: | ---: | ---: |
| Base game and DLC storage | 79 | 22 | 46 | 8 |
| Installed Workshop storage | 13 | 2 | 10 | 2 |
| Base game and DLC cargo stations | 60 | 23 | 15 | 3 |

Read `$VEHICLE_LOADING_FACTOR` and `$VEHICLE_UNLOADING_FACTOR` separately. They multiply the applicable loading or unloading rate for the resource. A value below 1 slows transfer. Six aggregate storages set **0.6× unloading**. `warehouse_open.ini` sets **5.7×** in both directions. The small and large road waste transfer stations with cranes set **13× loading** and **1.5× unloading**. The rail waste transfer station sets **15×** in both directions and supports **four wagons at once**. [Official building tokens](https://steamcommunity.com/sharedfiles/filedetails/?id=1885817861)

`$STATION_NOT_BLOCK` permits a road vehicle to enter while another vehicle is inside. Show **Non-blocking road bays** and the bay count together. Some definitions with two or more bays omit the flag, and some definitions with one bay include it. Detour and entry point tokens describe the vehicle routes. The wagon limit is a separate setting. For example, the two base rail aggregate loader variants set **20×** and **15× loading**. The 15× variant also declares two road bays and the non-blocking flag. [Official building tokens](https://steamcommunity.com/sharedfiles/filedetails/?id=1885817861)

## Water pumping throughput

The local pump definitions below were checked on Steam build **26953348**. The earlier scan used build **26898154**. [Steam depot record](https://steamdb.info/patchnotes/26953348/)

| Water pump | Installed definition | `$ENGINE_SPEED` | Inlets / outlets | Pressure boost per side with one active pipe |
| --- | --- | ---: | ---: | ---: |
| Small | `buildings_types/water_pumping_station_small.ini` | 60 | 1 / 1 | 6 bar |
| Large | `buildings_types/water_pumping_station_big.ini` | 120 | 3 / 3 | 12 bar |
| Early Start small | `dlc3/buildings/water_pump_small/building.ini` | 20 | 1 / 1 | 2 bar |
| Early Start large | `dlc3/buildings/water_pump_big/building.ini` | 60 | 3 / 3 | 6 bar |

The published test formula gives `ENGINE_SPEED ÷ 10` bar per side. Each side shares that boost among its active pipes. For example, three active outlets on the modern large pump get 4 bar each from the pump. The pump boost, elevation, and tank levels contribute to the net pressure across each pipe. The `$WATER_STORAGE_POSITION` value is 50 m at `buildings_types/water_reservoir_big.ini`. [Water pressure and flow tests](https://steamcommunity.com/sharedfiles/filedetails/?id=2973142931)

Estimate potential flow with **24 m³/day per bar of net pressure**. For example, 2 bar gives approximately 48 m³/day if the source, pipe, and destination support that flow. Small, medium, and large water pipes have nominal rates of **26.15, 56.55, and 127.23 m³/day**. A single large pipe can limit the flow of either modern pump on level ground. Use the conversion as a tooltip reference. Label a specific flow estimate with its pipe size and setup. [Water pressure and flow tests](https://steamcommunity.com/sharedfiles/filedetails/?id=2973142931), [Water infrastructure](https://wiki.hoodedhorse.com/Workers_Resources_Soviet_Republic/Water)

The tooltip estimates maximum flow with large pipes, adequate supply, and no elevation difference. It uses the smaller of the pump flow estimate and the nominal pipe capacity on the side with fewer connections. The expected rows are about 127 m³/day for the modern small pump, 288 m³/day for the modern large pump, 48 m³/day for the Early Start small pump, and 144 m³/day for the Early Start large pump. In-game verification is pending.

### In-game checks

Launch through Steam with this PowerShell command.

```powershell
Start-Process -FilePath 'C:\Program Files (x86)\Steam\steam.exe' -ArgumentList '-applaunch', '784150'
```

**Water pump flow — pending.** In a disposable republic with water management on and realistic mode off, build a staffed large water well, a powered small water pumping station, and a low, empty underground water reservoir. Put their foundations at the same elevation. Connect the well to the pump and the pump to the reservoir with large water pipes. Once flow stabilizes, record the inlet and outlet pressure and flow. Repeat with a large pump and with one medium pipe in place of the pump's large outlet pipe. Expect the medium outlet to lower the sustained flow. With a large inlet and outlet, expect flow near the large pipe rating if the well and height difference permit it. Record the values before the reservoir fills.

**Storage — pending.** Use the same launch command. In a disposable republic, build and power the large road waste transfer station with a crane and the large rail waste transfer station with a crane. Connect both road entrances to the same road. Put the same waste type in both storages. For each station, send two identical compatible waste trucks to load that waste. Enable **Wait until loaded** and dispatch the second truck while the first truck is still loading. Watch the entrance and bays. Expect the second truck to use a free bay on the flagged rail variant while the first truck is still inside. Record the behavior at both stations. If the second truck arrives after the first leaves, repeat with less waste in storage so the first truck stays in the bay.

## Implementation path

The implementation plan covers the two hover menus, the current loader baseline, the release fields, and the checks for each stage. [Implementation plan](IMPLEMENTATION-PLAN.md)
