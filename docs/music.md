# Music config

[music.json](../gamedata/entities/music.json) tells the game which music to play. The files are in the `Music` folder of GTA1.

`menu` plays in the menu. `city` is the street noise that you hear on foot, or in a car without a radio.

## Stations

```json
"head_radio": "Track4.wav"
```

Each radio station is one file. To play your own music, put a 16-bit `.wav` file in the `Music` folder and write its name here.

## Presets

```json
"muscle": [ "its_unleashed", "n_ct", "radio_76" ]
```

These are the stations that you can get in a car, like the buttons on a real car radio. The first one plays when you get in. Press **F5** for the next one.

You cannot change which preset a car has, because that comes from the GTA1 files. Some examples:

* `sports`: Beast GTS, Itali GTB, Penetrator
* `muscle`: Hotrod, Stallion, Thunderhead
* `retro`: Bug, Bulldog, Love Wagon
* `classic`: Impaler, Challenger, Panther
* `street`: Cossie, Jugular, Mamba
* `everyday`: Taxi, Mundano, Regal
* `pickup`: Pickup, Juggernaut
* `emergency`: Squad Car, Ambulance, Fire Truck

## Wrong track numbers

Not every copy of GTA1 has the same track numbers. Files from the CD are one number higher, and GTAFixer changes the order of the last three. The game sees this and plays the right files, so you do not have to change anything.
