# Weapons config

[gamedata/entities/weapons.json](../gamedata/entities/weapons.json) has the data of each weapon.

## Weapon fields

```json
{
    "weapon_type": "pistol",
    "fire_type": "projectile",
    "projectile_type": "bullet",
    "projectile_size": 0.025,
    "projectile_speed": 5.47,
    "projectile_object": 74,
    "projectile_hit_effect": 13,
    "projectile_hit_object_sfx": 43,
    "projectile_offset":
    [
        { "anim": "shoot_pistol_while_standing", "px": [8, 2] }
    ],
    "base_hit_range": 4.69,
    "base_fire_rate": 2.3,
    "base_ammo_limit": 99,
    "vehicle_damage": { "normal": 5, "durable": 2 },
    "shot_sfx": 33,
    "hud_sprite": 30
}
```

Sizes, distances and speeds are in map tiles. One map tile is one square of the city map (64 pixels).

| Field | Meaning |
|---|---|
| `weapon_type` | `fists`, `pistol`, `machinegun`, `flamethrower` or `rocket_launcher`. |
| `fire_type` | `melee` (hit near the ped) or `projectile` (shoots). |
| `base_hit_range` | Melee: reach. Projectile: how far it flies. In map tiles. |
| `base_fire_rate` | Shots per second. |
| `base_ammo_limit` | Max ammo. 0 is no limit. |
| `shots_per_clip` | Shots for 1 ammo. 1 if not set. |
| `vehicle_damage` | Damage to a car for each hit. See below. |
| `shot_sfx` | Sound of a shot (level sound index). |
| `hud_sprite` | Weapon icon on the screen (sprite index). |

Fields for `projectile` only:

| Field | Meaning |
|---|---|
| `projectile_type` | `bullet` (kills), `flame` (sets on fire) or `missile` (explodes). |
| `projectile_size` | Radius, in map tiles. |
| `projectile_speed` | Map tiles per second. |
| `projectile_object` | Object id of the projectile sprite. |
| `projectile_hit_effect` | Object id of the effect at a hit, for example 13 (spark). |
| `projectile_hit_object_sfx` | Sound of a hit (level sound index). |
| `projectile_offset` | Where the projectile starts, for each shoot animation: `px` is x and y in pixels from the ped center. |

## Vehicle damage

- One number: the same damage for all cars, for example `"vehicle_damage": 15`.
- `normal` and `durable`: `durable` is for buses, juggernauts and the jugular. If `durable` is not set, it is the same as `normal`.
- Not set: 15 for flame, 5 for other weapons.
