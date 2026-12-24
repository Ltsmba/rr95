#!/usr/bin/env python3
"""Print the real performance of the game's 15 bikes, from the player's own DATA/BIKESPEC.RSC.

Runs the game's own throttle, gear, drag and brake steps (AISTATE.C, BIKEPHYSICS.C) at 60 ticks a second for a rider of
average weight on a straight, flat road. 100 speed units are 1 mph on the game's speedometer.

    python bike_specs.py <game folder>
"""

import struct
import sys
from pathlib import Path

NAMES = ("Banzai Sport 450|Corsair Swallow|Kamikaze ZYX 250|Killer Rat|Perro Pico|Banzai Super Sport|Corsair Raven N|Diablo Vipera N|"
         "Kamikaze ZYX 750N|Stiletto Assassino N|Diablo Vampiro|DMG M10|Kamikaze ZYX 750|Perro Grande|Stiletto Aggressore").split("|")
PRICES = [4495, 3249, 3497, 5489, 2999, 29998, 18999, 40000, 21789, 34888, 13796, 16875, 11988, 9199, 6994]
AIR_DRAG, ROLL_DRAG, GRIP = 130, 8, 300         # the player's bike template in RACERS.C, the same for every bike


def drag(speed):
    return (AIR_DRAG * (speed >> 8) >> 8) + ROLL_DRAG


def ride(gears, power, rise):
    speed = gear = level = 0
    power *= 256
    reached = {}
    for tick in range(1, 60 * 90):
        level = min(power, level + power // min(rise, 15))
        speed += (gears[gear][1] * level >> 16) - drag(speed)
        speed = max(speed, 100)
        if gears[gear][2] < speed:
            gear = min(gear + 1, 5)
        elif speed < gears[gear][3]:
            gear = max(gear - 1, 0)
        for mph in (60, 100):
            if speed >= mph * 100:
                reached.setdefault(mph, tick / 60)
    return round(speed / 100), reached


data = (Path(sys.argv[1]) / "DATA" / "BIKESPEC.RSC").read_bytes()
print("| Type | Bike | Price | Top mph | 0-60 s | 0-100 s | 60-0 s | Turn-in | Grip | Weight | Toughness | Nitro |")
print("|---|---|---|---|---|---|---|---|---|---|---|---|")
for i, name in enumerate(NAMES):
    record = struct.unpack_from("<89i", data, 0x240 + i * 0x17C)
    h, nitro = record[7:83], record[83:]
    top, reached = ride([h[2 + k * 4:6 + k * 4] for k in range(6)], h[35], h[36])
    speed, ticks = 6000, 0
    while speed > 0:
        speed += h[42] - drag(speed)
        ticks += 1
    boost = f"{nitro[1] / 256:.2f}x, {nitro[3]} shots" if nitro[3] else "none"
    print(f"| {i} | {name} | ${PRICES[i]:,} | {top} | {reached[60]:.1f} | {reached[100]:.1f} | {ticks / 60:.1f} | {h[55]} | {h[52] * 100 // 256}% | {record[6]} | {h[74]} | {boost} |")
