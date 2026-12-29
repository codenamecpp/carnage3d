# Cities config

[gamedata/entities/cities.json](../gamedata/entities/cities.json) lists the cities that you can play.

## Game versions

The file has one list of cities for each GTA1 version: `demo`, `full`, `uk69` (London 1969) and `uk61` (London 1961). The game uses the list for its version.

## City fields

```json
{
    "id": "liberty_city",
    "title_textid": "city0",
    "map": "NYC.CMP",
    "missions":
    [
        { "section": 1 }
    ],
    "fences": [ 46, 51, 55 ],
    "posts": [97],
    "traffic_car_models":
    {
        "taxi": 19,
        "mundano_1": 11,
        "beast_gts_1": 1
    }
}
```

| Field | Meaning |
|---|---|
| `id` | City name for the command line, for example `-city liberty_city`. |
| `title_textid` | Text id of the city name in the menu. |
| `map` | Map file of the city. The game hides the city if this file does not exist. See below. |
| `missions` | Missions in the menu. See below. |
| `multiplayer_missions` | Optional. Missions in the menu when there is more than one player. |
| `fences` | Tile numbers that become thin walls. |
| `posts` | Tile numbers that become small posts. |
| `traffic_car_models` | Car models in the traffic. See below. |

## Missions

`section` is the number of the mission section in `MISSION.INI`, for example `1` for `[1]`.

The game loads the map that the mission section names. It uses `map` of the city only when it cannot load a mission.

## Traffic car models

Each line is `"model name": count`.

- **Model name**: a car model of the city, for example `taxi`. All names are in [src/enums_impl.cpp](../src/enums_impl.cpp) (`eVehicleModel`).
- **Count**: how often the model is used. With `"taxi": 2` and `"bug": 1`, there are 2 times more taxis than bugs.

The game skips a line with an unknown model or a count less than 1, and writes a warning in the log.
