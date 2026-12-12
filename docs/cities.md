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
        { "id": "gangsta_bang", "title_textid": "mission1", "player_start": [ { "block": [105, 119, 4], "direction": 256 } ] }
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
| `map` | Map file of the city. |
| `missions` | Missions in the menu: `id`, `title_textid` and `player_start`. See below. |
| `fences` | Tile numbers that become thin walls. |
| `posts` | Tile numbers that become small posts. |
| `traffic_car_models` | Car models in the traffic. See below. |

## Player start

`player_start` is a list with one start for each player:

- `block`: x, y and z of the map block where the player stands. z counts from the top of the map, as in `MISSION.INI`.
- `direction`: where the player looks. 0 to 1023 is one full turn, 256 is a quarter turn.

When there are more players than starts, the other players start next to the first player.

Each start must be on a road, a pavement or a field. If a start is not, the game shows a warning and uses a default start.

## Traffic car models

Each line is `"model name": count`.

- **Model name**: a car model of the city, for example `taxi`. All names are in [src/enums_impl.cpp](../src/enums_impl.cpp) (`eVehicleModel`).
- **Count**: how often the model is used. With `"taxi": 2` and `"bug": 1`, there are 2 times more taxis than bugs.

The game skips a line with an unknown model or a count less than 1, and writes a warning in the log.
