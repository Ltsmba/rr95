#ifndef RR95_OWNED_WEAPON_BRIDGE_H
#define RR95_OWNED_WEAPON_BRIDGE_H

/* A new career: the rider has what the game gives them. */
void rr95_owned_weapon_reset(void);

/* Big Game only. At the start of a race the player's rider gets the weapon the player owns. At the end the player keeps
 * what is in the rider's hand, or nothing after a wreck or an arrest. The end must be told before the race is torn down.
 * The outcome is told when the race decides it, so a race the player quits has none. */
void rr95_weapon_race_begin(void);
void rr95_weapon_race_outcome(int state);
void rr95_weapon_race_end(void);

/* A tire iron in a race is the game's club, number 1, in the hand of this rider: the player's own, until a rival steals it.
 * NULL while nobody has one. */
struct Rider;
struct Rider *rr95_tire_iron_rider(void);
void rr95_weapon_stolen(struct Rider *thief, struct Rider *victim);
/* What the victim's bike loses by a blow that does this much to its rider; 0 without the iron. */
int rr95_weapon_bike_damage(struct Rider *rider, int damage);

/* Adds to the repair bill or the fine that the weapon is gone too. */
void rr95_weapon_lost_note(char *text, unsigned capacity);

#endif
