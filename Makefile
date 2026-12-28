all:
	cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
	cmake --build build --parallel

get_demoversion:
	mkdir -p gamedata/demoversions
	cd gamedata/demoversions 
	wget --retry-on-http-error=503 --tries=5 "https://web.archive.org/web/20200930091556/https://www.rockstargames.com/gta/demos/gtaects.zip" -O gamedata/demoversions/gtaects.zip
	unzip gamedata/demoversions/gtaects.zip -d gamedata/demoversions

run:
	./build/carnage3d

run_demoversion:
	./build/carnage3d -gtadata "gamedata/demoversions/GTAECTS/GTADATA"
