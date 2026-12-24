# Greasy Pete's Garage on The Street

A fourth entry on The Street, between Der Panzer Klub and Olley's Skoot-A-Rama, with its own building in the picture. The sign, windows, lamp and doorway light up when it is highlighted. Enter opens the garage, a room with five numbered bays. The player can own up to five bikes, one per bay, and picks which one to ride.

## How the picture is made

No EA art ships with the mod. At run time the game:

1. decodes the player's own Street picture (and the Klub's, Olley's or Go Home's lit patch),
2. slides the two buildings apart,
3. lays `street-off.png` or `street-lit.png` into the gap,
4. puts the bike the player rides in the doorway, with the next one they own (in bay order) behind it. These are the same cut-outs as in the room below, so any of the 15 bikes can stand there (`door_layer()`; positions `door_front`, `door_back` and, with one bike, `door_alone`).

The PNGs in `assets\rr95data\GARAGE\` are our own work. `tools\big_game\garage_art.py` paints the exterior ones:

```
python tools\big_game\garage_art.py <output folder> --preview <game folder> <preview folder>
```

The approved exterior is the "Filthy" mockup (2 of 3). Copy the PNGs from the output folder into `GARAGE\` and rebuild. **Preview pictures contain EA art: never ship or commit them.** The script and `garage.c` share the positions of the two buildings and the gap, so change both together. The previews show an empty doorway. The game draws its name and cash strip over rows 380 to 414 and the menu below that, so anything important in the picture must sit above them.

The description shown when the garage is highlighted must stay on one line, or it covers the sign. The four picker entries are as narrow as they can be without wrapping (145, 190, 200 and 105 wide), measured with the English names only.

If any of the PNGs is missing, The Street keeps its original three entries.

## The room

The menu has six entries: five bays and "The Street". The lamp over the chosen bay is on. Enter on a bay with a bike in it makes that the bike the player rides.

- The bikes come from `owned_bikes.c`; see below.
- `room-1.png` to `room-5.png` are the same room with a different lamp on. `python tools\big_game\garage_room.py <output folder>` renders them (about a minute; it compiles `garage_room.cpp` with rr95's bundled compiler). They contain no game art.
- The bike is cut from the player's own `SHOWROOM` picture of it, and Pete from `RESULTS\WRECK4` (the mechanic; head and shoulders only). Only traced outlines ship, in `src/features/garage_bikes.h`, written by `python tools\big_game\garage_bikes.py --header <file>`. Where the showroom hides the back of a bike, a matching part of another bike of its class is borrowed and recoloured.
- Each bike is scaled to fit its bay and tilted slightly so both tyres follow the bay lines. The bays fan out, so further right a bike is drawn narrower and steeper (`bay_across`, `bay_slope`). Any bay can hold a bike: `bay_bike()` decides which.
- Under the bike's name are four bars: Speed, Handling, Toughness and Nitro. See `BIKE_STATS.md`. They only show for a bay with a bike in it.
- The picture name is `Garage/<lit bay>/<bike in each bay, -1 for none>`, because the game caches pictures by name. The Street's names carry its two bikes for the same reason, such as `Street/Klub+4,5` (`rr95_garage_street()`).
- Each bike is drawn once lit and once dark, Pete once, and `garage.c` keeps its ten finished pictures (The Street too), so moving between bays takes a few milliseconds instead of about 150.
- The bay positions are shared by `garage_room.cpp`, `garage_room.py` and `garage.c` (`first_bay`, `bay_row`, `bay_step`).

## Owning several bikes

`src/features/owned_bikes.c` holds five bays and the active one. The active bay's bike is always the same as `g_abLocalPlayer[PLAYER_BIKE]`, the byte the game itself races, repairs and trades in. If the game changes that byte by itself, the garage starts over with that one bike.

- **Buy with Trade**: half the old bike's list price counts as cash (the game's own rule), and the new bike takes the active bay. The button shows what is left to pay, or "Trade, Get Back" when the old bike is worth more.
- **Buy Without Trade**: cash only. The bike goes into the first empty bay; the game then asks "RIDE IT NOW?" (`ask_to_ride()` in `bike_shop.c`). "Yes, Ride It" makes it the ride; "No, Park It" or Escape leaves it in its bay.
- In the garage a prompt right of the bars shows the Enter key (or the pad's bottom button) and "Ride this bike", or "This is your ride".
- A bike already in any bay is refused. With five bikes only a trade works: a player with the cash is told "NO ROOM!" (`no_room()`) and can still pick the trade. Without the cash the usual answers apply, "IN YOUR DREAMS!" or the hint to trade.
- Olley's strip shows "Cash On Hand" and "Cash + Trade In Value". `rr95_garage_status()` draws the strip itself, in the largest letters that fit (32 down to 20), so the player's name stays on it.
- A new character restarts the career with one bike, as in the original game. So does a bill that even the spare bikes cannot cover; see below.

`src/features/bike_shop.c` changes the bike screen's buttons at startup, so the game's own `OnBuyBike` is unused while the garage is on.

## Bills the player cannot pay

The game bills the player after a wreck (a tenth of the ridden bike's price) or a bust ($400 per level). When cash is short, `rr95_bike_bill_pay()` in `src/features/bike_bill.c` sells spare bikes at half list price, cheapest list price first, until the bill is paid, and the player keeps the change. The ridden bike is never sold, even if it is the cheapest.

- The result message screen (33) then shows "Bike(s) Sold to Cover Costs" with the bill, cash, each sale and what is left. `rr95_bike_bill_prepare()` switches that screen between this and the game's own messages.
- The most that can be sold at once is three (a $4,000 Vipera N repair with no cash and the three cheapest bikes). The $2,000 fine takes at most two.
- If all spares together are not enough, nothing is sold and the career restarts as in the original, with "Selling every spare bike still won't cover it."

## Saves

16 bytes follow the game's 160: `GPG1`, active bay, five bike types (255 for none), two zeros, and a checksum mixed with the image's own. The game's own load code reads only the first 160. A save without them, or one saved over by another program since, loads with only the bike being ridden. Backups and copies made by rr95 carry the whole file.

## rr95 files changed

- New: `src/features/garage.c`, `src/features/garage.h`, `src/features/garage_bikes.h` (generated), `src/features/bike_stats.c/.h`, `src/features/bike_shop.c/.h`, `src/features/bike_bill.c/.h`, `src/features/owned_bikes.c/.h`, `src/compat/garage_bridge.h`, `src/compat/owned_bikes_bridge.h`, `tests/owned_bikes.c`
- Hooks: `src/app/display_menu.c`, `src/app/main.c`, `src/compat/display_menu_bridge.h`, `src/compat/screen_images_native.c`, `src/features/full_color_pictures.c/.h`, `src/features/widescreen.c/.h`, `src/features/sharp_text.c` (faster rounding)
- Game tables: `src/game/MENUINPUT.H` (screen 36), `src/game/SCREENSTATE.H` (37 screens), `src/game/SCREENIMAGE.C`
- Game code: `src/game/MENUSCREENS.C` (strip text, career reset, unpaid bills), `src/game/SAVELOAD.C` (bikes behind the save image)
- Build and tests: `CMakeLists.txt`, `tests/screen_runtime.c` and `tests/restroom_pictures.c` (stubs), `tests/save_runtime.c` (saving and loading several bikes)
