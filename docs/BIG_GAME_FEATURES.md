# Big Game features

This branch is a modified version of [rr95](https://github.com/xzyxzy/rr95) 1.0.0 (commit 1d1d5cd), changed in December 2026. It is not an official rr95 release. The code and new art were made with Claude (AI). Everything is under rr95's license, AGPL-3.0.

| Feature | Details | Main files in `src/features` |
|---|---|---|
| Greasy Pete's Garage, five bikes, buying with or without a trade, selling spares to cover bills | [GARAGE.md](GARAGE.md) | `garage.c`, `owned_bikes.c`, `bike_shop.c`, `bike_bill.c` |
| Lost & Found weapon shop, tire iron, weapons kept between races | [WEAPON_SHOP.md](WEAPON_SHOP.md) | `weapon_shop.c`, `weapon_shop_picture.c`, `owned_weapon.c`, `weapon_race.c`, `tire_iron.c` |
| Stat bars | [BIKE_STATS.md](BIKE_STATS.md) | `bike_stats.c` |

Also here: the CD player's four disc pictures are new drawings instead of scans of the official labels.

## Status

- Build and test as described in [BUILDING.md](BUILDING.md). The x86 tests pass. x64 has not been built and the 1996 CD version has not been tried.
- The features are always on. There is no setting for them yet, and the new text is English only.
- Big Game saves get 16 extra bytes at the end. Saves without them still load.

## Art

`assets/rr95data/GARAGE`, `assets/rr95data/SHOP` and `src/features/tire_iron_pixels.h` hold new art only. The bikes, Pete, the shop's wall and its seller are cut from the player's own copy of the game while it runs.

The scripts that made the art are in `tools/big_game`. Some of them read a copy of the game from a folder named `game` in the root of the source. Do not commit that folder, or the previews they make from it.
