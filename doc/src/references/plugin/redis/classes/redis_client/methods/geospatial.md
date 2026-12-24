# Geospatial methods
These methods store places on Earth by longitude and latitude, and find those that are near a point.

1. `int64 redis_client::geoadd(const string&in key, double longitude, double latitude, const string&in member);`
2. `double[]@[]@ redis_client::geopos(const string&in key, string[]@ members);`
3. `double redis_client::geodist(const string&in key, const string&in member1, const string&in member2, const string&in unit = "m");`
4. `string[]@ redis_client::georadius(const string&in key, double longitude, double latitude, double radius, const string&in unit, bool withcoord = false, bool withdist = false, bool withhash = false, int64 count = -1);`
5. `string[]@ redis_client::georadiusbymember(const string&in key, const string&in member, double radius, const string&in unit, bool withcoord = false, bool withdist = false, bool withhash = false, int64 count = -1);`
6. `dictionary@[]@ redis_client::georadius_places(const string&in key, double longitude, double latitude, double radius, const string&in unit, int64 count = -1);`
7. `dictionary@[]@ redis_client::georadiusbymember_places(const string&in key, const string&in member, double radius, const string&in unit, int64 count = -1);`
8. `string redis_client::geohash(const string&in key, const string&in member);`

## Arguments:
* const string&in key: the key that holds the places.
* double longitude, double latitude (1, 4, 6): the position in degrees. The longitude comes first.
* const string&in member (1, 5, 7, 8): the name of a place.
* string[]@ members (2): the names of the places to look up.
* const string&in member1, const string&in member2 (3): the places to measure the distance between.
* const string&in unit (3, 4, 5, 6, 7): `m` for metres, `km` for kilometres, `mi` for miles or `ft` for feet.
* double radius (4, 5, 6, 7): how far away a place may be.
* bool withcoord, bool withdist, bool withhash (4, 5): ask the server for more information. It isn't returned, see the remarks.
* int64 count = -1 (4, 5, 6, 7): the maximum number of places to return. If it isn't positive there is no limit.

## Returns:
* geoadd: 1 if the place is new, 0 if it already existed and was moved.
* geopos: for each member an array with its longitude and latitude, or an empty array if it doesn't exist.
* geodist: the distance, or -1 if one of the places doesn't exist or the command failed.
* georadius and georadiusbymember: the names of the places within the radius.
* georadius_places and georadiusbymember_places: a dictionary for each place within the radius, see the remarks. The array is empty if there are none or the command failed.
* geohash: the position as a short text in the Geohash format, or an empty string if the place doesn't exist.

## Remarks:
georadius() and georadiusbymember() only ever return the names, even if withcoord, withdist or withhash is true. Use georadius_places() and georadiusbymember_places() to get the details too.

The dictionaries that georadius_places() and georadiusbymember_places() return have these keys:
* member: a string with the name of the place.
* distance: a double with the distance from the centre in the given unit.
* longitude and latitude: doubles with the position of the place in degrees.
* hash: an int64 with the position as the number that Redis stores and sorts by. It isn't the text that geohash() returns.

The positions are on the surface of the Earth and aren't stored exactly, so this isn't suitable for the map of a game. The poles are not supported.

## Example:
```NVGT
#pragma plugin redis
void main() {
	redis_client r;
	if (!r.connect("localhost", 6379)) {
		println("Could not connect: " + r.last_error);
		return;
	}
	r.geoadd("cities", 2.3522, 48.8566, "Paris");
	r.geoadd("cities", -0.1276, 51.5072, "London");
	r.geoadd("cities", 13.4050, 52.5200, "Berlin");
	println(round(r.geodist("cities", "Paris", "London", "km"), 0) + " kilometres");
	string[]@ near = r.georadius("cities", 2.0, 49.0, 500, "km");
	for (uint i = 0; i < near.length(); i++) println(near[i]); // Paris and London.
	dictionary@[]@ places = r.georadius_places("cities", 2.0, 49.0, 500, "km");
	for (uint i = 0; i < places.length(); i++) println(string(places[i]["member"]) + " is " + round(double(places[i]["distance"]), 0) + " kilometres away");
	string[] names = {"Berlin"};
	double[]@[]@ positions = r.geopos("cities", names);
	if (positions.length() > 0 && positions[0].length() == 2) println("Longitude " + positions[0][0] + ", latitude " + positions[0][1]);
	r.del("cities");
	r.disconnect();
}
```
