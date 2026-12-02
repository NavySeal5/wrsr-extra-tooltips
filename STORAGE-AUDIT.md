# Storage definition audit

Steam build **26953348**. Each row is one definition with an active `$TYPE_STORAGE` token. Paths in the first table are relative to the game's `media_soviet` directory. Paths in the second table are relative to `steamapps/workshop/content/784150`. The local Workshop development directory had zero storage definitions.

A dash means the definition omits the multiplier or wagon limit. The non-blocking column records `$STATION_NOT_BLOCK`. The road bays column counts `$VEHICLE_STATION` entries. These values describe the installed files. Actual loading times and simultaneous vehicle access remain pending in-game checks.

## Base game and DLC

| Definition | Loading factor | Unloading factor | Non-blocking road bays | Road bays | Wagon limit |
| --- | ---: | ---: | --- | ---: | ---: |
| `buildings_types/alumina_storage.ini` | 3× | 3× | Flag absent | 1 | — |
| `buildings_types/containerstorage_big.ini` | — | — | Flag absent | 2 | — |
| `buildings_types/containerstorage_small.ini` | — | — | Flag absent | 1 | — |
| `buildings_types/livestock_storage.ini` | — | — | Flag absent | 2 | — |
| `buildings_types/muddy_gravelstorage.ini` | — | — | Flag absent | 1 | — |
| `buildings_types/muddy_landfill.ini` | — | — | Flag absent | 2 | — |
| `buildings_types/muddy_openstorage.ini` | — | — | Flag absent | 1 | — |
| `buildings_types/oil_storage.ini` | — | — | Flag absent | 1 | — |
| `buildings_types/oil_storage2.ini` | — | — | Flag absent | 0 | — |
| `buildings_types/oil_storage3.ini` | — | — | Flag absent | 0 | — |
| `buildings_types/spaceforvehicles_big.ini` | 4.0× | 4.0× | Flag absent | 2 | — |
| `buildings_types/spaceforvehicles_small.ini` | 4.0× | 4.0× | Flag absent | 2 | — |
| `buildings_types/storage_cement_v2.ini` | 2× | 2× | Flag absent | 2 | — |
| `buildings_types/storage_cement.ini` | — | — | Flag absent | 2 | — |
| `buildings_types/storage_grain.ini` | — | — | Flag absent | 2 | — |
| `buildings_types/storage_meat.ini` | — | — | Flag absent | 2 | — |
| `buildings_types/storage_rumble_big.ini` | — | 0.6× | Flag absent | 2 | — |
| `buildings_types/storage_rumble_small.ini` | — | 0.6× | Flag absent | 2 | — |
| `buildings_types/warehouse_covered_combined.ini` | — | — | Flag absent | 1 | — |
| `buildings_types/warehouse_open_combined_big.ini` | 4.0× | 4.0× | Flag absent | 2 | — |
| `buildings_types/warehouse_open_combined.ini` | 5.0× | 5.0× | Flag absent | 2 | — |
| `buildings_types/warehouse_open.ini` | 5.7× | 5.7× | Flag absent | 2 | — |
| `buildings_types/waste_storage_basic_big.ini` | — | — | Flag absent | 2 | — |
| `buildings_types/waste_storage_basic_small.ini` | — | — | Flag absent | 0 | — |
| `buildings_types/waste_storage_crane_big_rail.ini` | 15.0× | 15.0× | Yes | 2 | 4 |
| `buildings_types/waste_storage_crane_big.ini` | 13.0× | 1.5× | Flag absent | 2 | — |
| `buildings_types/waste_storage_crane_small.ini` | 13.0× | 1.5× | Flag absent | 2 | — |
| `cwc/buildings/AggregateStorage1/building.ini` | — | 0.6× | Flag absent | 2 | — |
| `cwc/buildings/AggregateStorage2/building.ini` | — | 0.6× | Flag absent | 2 | — |
| `cwc/buildings/AggregateStorage3/building.ini` | — | 0.6× | Yes | 2 | — |
| `cwc/buildings/AggregateStorage4/building.ini` | — | 0.6× | Yes | 2 | — |
| `cwc/buildings/DryBulkSilo1/building.ini` | 3× | 3× | Yes | 2 | — |
| `cwc/buildings/DryBulkSilo2/building.ini` | 3× | 3× | Yes | 2 | — |
| `cwc/buildings/DryBulkSilo3/building.ini` | 3× | 3× | Yes | 2 | — |
| `cwc/buildings/magazyn1/building.ini` | — | — | Flag absent | 2 | — |
| `cwc/buildings/magazyn2/building.ini` | — | — | Yes | 2 | — |
| `cwc/buildings/magazyn3/building.ini` | — | — | Yes | 2 | — |
| `cwc/buildings/magazyn4/building.ini` | — | — | Yes | 2 | — |
| `cwc/buildings/magazyn5/building.ini` | — | — | Yes | 3 | — |
| `cwc/buildings/magazyn6/building.ini` | — | — | Yes | 2 | — |
| `cwc/buildings/magazyn7/building.ini` | — | — | Yes | 2 | — |
| `cwc/buildings/magazyn8/building.ini` | — | — | Yes | 2 | — |
| `cwc/buildings/magazyn9/building.ini` | — | — | Yes | 3 | — |
| `cwc/buildings/MeatStorage/building.ini` | — | — | Yes | 2 | — |
| `cwc/buildings/silos_1/building.ini` | — | — | Yes | 2 | — |
| `cwc/buildings/silos_2/building.ini` | — | — | Yes | 2 | — |
| `cwc/buildings/silos_3/building.ini` | — | — | Yes | 2 | — |
| `cwc/buildings/silos_4/building.ini` | — | — | Yes | 2 | — |
| `cwc/buildings/silos_5/building.ini` | — | — | Yes | 2 | — |
| `cwc/buildings/silos_6/building.ini` | — | — | Yes | 2 | — |
| `cwc/buildings/silos_7/building.ini` | — | — | Yes | 2 | — |
| `cwc/buildings/silos_8/building.ini` | — | — | Yes | 2 | — |
| `cwc/buildings/space_for_vehicles_large/building.ini` | — | — | Yes | 2 | — |
| `dlc3/buildings/cement_silo_small1/building.ini` | — | — | Yes | 1 | — |
| `dlc3/buildings/cement_silo_small2/building.ini` | — | — | Yes | 2 | — |
| `dlc3/buildings/cement_silo1/building.ini` | 2× | 2× | Yes | 2 | — |
| `dlc3/buildings/cement_silo2/building.ini` | 2× | 2× | Yes | 2 | — |
| `dlc3/buildings/h_pasture/building.ini` | — | — | Yes | 2 | — |
| `dlc3/buildings/livestock_hall/building.ini` | — | — | Flag absent | 2 | — |
| `dlc3/buildings/open_storage_basic/building.ini` | — | — | Flag absent | 2 | — |
| `dlc3/buildings/silo1/building.ini` | — | — | Yes | 3 | — |
| `dlc3/buildings/silo2/building.ini` | — | — | Yes | 3 | — |
| `dlc3/buildings/silo3/building.ini` | — | — | Yes | 3 | — |
| `dlc3/buildings/silo4/building.ini` | — | — | Yes | 3 | — |
| `dlc3/buildings/silo5/building.ini` | — | — | Yes | 2 | — |
| `dlc3/buildings/spaceforvehicles/building.ini` | 3.0× | 3.0× | Flag absent | 2 | — |
| `dlc3/buildings/warehouse1/building.ini` | — | — | Yes | 2 | — |
| `dlc3/buildings/warehouse2/building.ini` | — | — | Yes | 2 | — |
| `dlc3/buildings/warehouse3/building.ini` | — | — | Yes | 2 | — |
| `dlc3/buildings/warehouse4/building.ini` | — | — | Yes | 2 | — |
| `dlc3/buildings/warehouse5/building.ini` | — | — | Yes | 2 | — |
| `dlc3/buildings/warehouse6/building.ini` | — | — | Yes | 2 | — |
| `dlc3/buildings/warehouse7/building.ini` | — | — | Flag absent | 2 | — |
| `dlc5/buildings/hypergolic_storage1/building.ini` | — | — | Yes | 2 | — |
| `dlc5/buildings/hypergolic_storage2/building.ini` | — | — | Yes | 3 | — |
| `dlc5/buildings/hypergolic_storage3/building.ini` | — | — | Yes | 3 | — |
| `dlc5/buildings/lox_storage1/building.ini` | — | — | Yes | 2 | — |
| `dlc5/buildings/lox_storage2/building.ini` | — | — | Yes | 2 | — |
| `dlc5/buildings/lox_storage3/building.ini` | — | — | Yes | 2 | — |

## Installed Workshop items

| Definition | Loading factor | Unloading factor | Non-blocking road bays | Road bays | Wagon limit |
| --- | ---: | ---: | --- | ---: | ---: |
| `1928441672/largeoilstorage/building.ini` | — | — | Flag absent | 2 | — |
| `1928441672/largeoilstoragerail/building.ini` | — | — | Flag absent | 2 | — |
| `3129938304/corrugatedstore/building.ini` | — | — | Yes | 3 | — |
| `3282359449/opticontainer_transfer_1/building.ini` | — | — | Yes | 2 | — |
| `3282359449/opticontainer_transfer_2/building.ini` | — | — | Yes | 4 | — |
| `3282359449/opticontainer_transfer_3/building.ini` | — | — | Yes | 2 | — |
| `3282359449/opticontainer_transfer_4/building.ini` | — | — | Yes | 1 | — |
| `3282359449/opticontainer_transfer_5/building.ini` | — | — | Yes | 2 | — |
| `3586070977/tank/building.ini` | — | — | Flag absent | 1 | — |
| `3628996629/long_warehouse/building.ini` | 2× | 2× | Yes | 3 | — |
| `3628996629/medium_warehouse/building.ini` | — | — | Yes | 2 | — |
| `3628996629/medium_warehouse2/building.ini` | 2× | 2× | Yes | 3 | — |
| `3628996629/small_warehouse/building.ini` | — | — | Yes | 3 | — |
