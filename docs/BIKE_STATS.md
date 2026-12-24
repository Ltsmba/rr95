# Bike statistics

Every bike has its own record in the game's `DATA\BIKESPEC.RSC` (`BikeSpec` in `src/game/RACEINIT.H`, loaded by `LoadRacerSpecs` in `RACERS.C`). The race uses it; the menus never show it. The table is worked out by `python tools\big_game\bike_specs.py <game folder>` from the game's own formulas. It has not been checked against the speedometer in a race yet.

| Type | Bike | Price | Top mph | 0-60 s | 0-100 s | 60-0 s | Turn-in | Grip | Weight | Toughness | Nitro |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 0 | Banzai Sport 450 | $4,495 | 123 | 4.5 | 12.0 | 1.4 | 50 | 125% | 196 | 160 | none |
| 1 | Corsair Swallow | $3,249 | 113 | 5.3 | 16.1 | 1.4 | 60 | 82% | 256 | 142 | none |
| 2 | Kamikaze ZYX 250 | $3,497 | 113 | 4.5 | 13.8 | 1.1 | 45 | 100% | 164 | 90 | none |
| 3 | Killer Rat | $5,489 | 128 | 4.1 | 9.9 | 1.4 | 40 | 76% | 196 | 160 | none |
| 4 | Perro Pico | $2,999 | 102 | 5.0 | 21.2 | 0.8 | 25 | 125% | 128 | 128 | none |
| 5 | Banzai Super Sport | $29,998 | 159 | 3.6 | 7.3 | 0.8 | 30 | 156% | 196 | 320 | none |
| 6 | Corsair Raven N | $18,999 | 148 | 3.5 | 7.5 | 1.0 | 45 | 100% | 256 | 160 | 1.12x, 10 shots |
| 7 | Diablo Vipera N | $40,000 | 172 | 3.0 | 6.1 | 0.8 | 30 | 125% | 196 | 256 | 1.50x, 10 shots |
| 8 | Kamikaze ZYX 750N | $21,789 | 148 | 3.4 | 7.6 | 1.0 | 50 | 132% | 320 | 196 | 1.25x, 10 shots |
| 9 | Stiletto Assassino N | $34,888 | 164 | 3.1 | 6.5 | 0.9 | 40 | 132% | 196 | 196 | 1.38x, 10 shots |
| 10 | Diablo Vampiro | $13,796 | 138 | 3.6 | 8.1 | 1.0 | 50 | 118% | 256 | 160 | none |
| 11 | DMG M10 | $16,875 | 143 | 3.7 | 7.8 | 1.9 | 70 | 118% | 384 | 396 | none |
| 12 | Kamikaze ZYX 750 | $11,988 | 133 | 4.0 | 9.4 | 1.4 | 65 | 125% | 320 | 256 | none |
| 13 | Perro Grande | $9,199 | 128 | 3.9 | 8.5 | 0.9 | 30 | 156% | 164 | 160 | none |
| 14 | Stiletto Aggressore | $6,994 | 123 | 4.1 | 10.2 | 1.1 | 40 | 100% | 196 | 128 | none |

- **Turn-in**: ticks (1/60 s) to reach full lean. Lower is quicker. Heavier riders are slightly slower.
- **Grip**: 100% is the grip scale 256. It decides how hard the bike can corner, brake and accelerate before it slides.
- **Weight**: raw number. It only changes how much the rider's weight matters. Power and braking are scaled by it, and all bikes hit equally hard in a collision.
- **Toughness**: damage the bike takes before it breaks.
- **Nitro**: only four super bikes have it.
- The same record holds six gears (engine speed, pull, shift up, shift down), time to stand the bike up, steering while braking and how easily the bike is knocked over.
- Gravity, suspension and drag are the same for all 15.

The bike type number (`PLAYER_BIKE`) is **not** the showroom order. Use `BikeTypeToLocaleId`.

## The bars

`src/features/bike_stats.c` draws them, in the garage and at Olley's. At Olley's (`rr95_bike_shop_stats()` in `bike_shop.c`) they stay in one place in the three showrooms, at the top left just below the line of the bike's name, so they are easy to compare while moving between bikes. On a bike's own page they take the lower corner of the picture across from the description. The game's own text is unchanged, and the bars go away when an answer such as WAKE UP! covers the picture. It reads `BIKESPEC.RSC` when first needed and measures every bike against the best one in the file, so the best bike always has a full bar.

- **Speed**: 40% top speed, 20% 0-60, 25% 0-100, 15% braking, each compared with the best bike, then scaled so the fastest bike is full.
- **Handling**: turn-in only.
- **Toughness**: the toughness number.
- **Nitro**: the extra push (1.12x is a quarter bar, 1.50x a full one). Bikes without it get a dead bar marked NONE.

| Bike | Speed | Handling | Toughness | Nitro |
|---|---|---|---|---|
| Banzai Sport 450 | 63% | 50% | 40% | none |
| Corsair Swallow | 56% | 42% | 36% | none |
| Kamikaze ZYX 250 | 61% | 56% | 23% | none |
| Killer Rat | 68% | 63% | 40% | none |
| Perro Pico | 58% | 100% | 32% | none |
| Banzai Super Sport | 90% | 83% | 81% | none |
| Corsair Raven N | 84% | 56% | 40% | 25% |
| Diablo Vipera N | 100% | 83% | 65% | 100% |
| Kamikaze ZYX 750N | 84% | 50% | 50% | 50% |
| Stiletto Assassino N | 94% | 63% | 50% | 75% |
| Diablo Vampiro | 79% | 50% | 40% | none |
| DMG M10 | 75% | 36% | 100% | none |
| Kamikaze ZYX 750 | 71% | 39% | 65% | none |
| Perro Grande | 76% | 83% | 40% | none |
| Stiletto Aggressore | 69% | 63% | 32% | none |

The artwork is `stat-bars.png`, painted by `python tools\big_game\stat_bars.py assets\rr95data\GARAGE`. No game art is in it. The script and `bike_stats.c` share the same positions, so change both together.
