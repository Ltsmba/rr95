# Lost & Found (weapon shop)

The fifth choice in Der Panzer Klub. Big Game Mode only.

## Rules
- The player carries one weapon. Club $200, chain $300, tire iron $500 (`src/features/owned_weapon.h`).
- The club is sold from the start, the chain from level 2, the tire iron from level 3. Until then it hangs behind a barred door and the
  text says "Reach Level 2" or "Reach Level 3". What the player has (starting, stolen or bought) is never locked; once lost, it is again.
- With several owned, the player picks one for free and the seller holds the others, safe from rivals, wrecks and arrests.
- Bought, stolen and starting weapons all count the same: whatever is in hand is owned and he holds it when the player takes another.
- A new career starts with the game's own weapon for that rider: chain for Axle and Pearl, club for Jon and Slim Jim, none for the rest.
- The weapon goes into every race. After a finished race the player keeps whatever is in the rider's hand, so a stolen weapon
  is kept and a lost one stays lost.
- A wreck or an arrest takes it, and the repair bill or fine says so. Quitting a race keeps it, though the game still charges the repairs of a wreck.
- Saved in bytes 10 (in hand) and 11 (held) of the 16 bytes behind the save image. Older saves get the rider's starting weapon.

## Tire iron
- Hurts a rider like the club (+25%; chain +50%) and takes four times that from the bike: 24 to 40 a hit from a healthy rider, where bikes have
  90 to 396 and a kick takes 1 to 3. A rival whose bike is at zero is thrown off and waits by it, then rides on with a quarter of its health.
- In a race it is the game's own club (number 1) with a note of which rider has it, so swings, sounds, reach and theft are the club's.
  A rival who steals it hits the player's bike the same way, and the player can steal it back. Rivals never bring one.
- Its drawings are the club's twelve, large and small, with the bat taken out and the iron put in when the game loads them.
  `src/features/tire_iron_pixels.h` holds only our own pixels and is made by `tools/big_game/race_art/export.py`. The road shadow is still the club's.

## Files
- `tire_iron.c` the drawings in the race
- `owned_weapon.c` buying and the saved byte, `weapon_race.c` start and end of a race
- `weapon_shop.c` the menus and texts, `weapon_shop_picture.c` puts the scene together
- `assets/rr95data/SHOP/` our own art: club, chain, tire iron and the cages (dim and lit), the metal board and the counter, made by `tools/big_game/shop_art/goods.py`.
  The wall, the sign and the seller are cut from the player's own copy of the game while it runs; none of it is shipped.
- Tests: `tests/owned_weapon.c`, `tests/tire_iron.c`, `tests/owned_bikes.c`, `tests/save_runtime.c`
