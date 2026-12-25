# set
Change a setting.

1. `void layered_configuration::set(const string&in key, const string&in value, configuration_layer layer = CONFIGURATION_SETTINGS);`
2. `void layered_configuration::set(const string&in key, int64 value, configuration_layer layer = CONFIGURATION_SETTINGS);`
3. `void layered_configuration::set(const string&in key, double value, configuration_layer layer = CONFIGURATION_SETTINGS);`
4. `void layered_configuration::set(const string&in key, bool value, configuration_layer layer = CONFIGURATION_SETTINGS);`

## Arguments:
* const string&in key: the key, such as "audio.volume".
* value: the new value.
* configuration_layer layer = CONFIGURATION_SETTINGS: the layer to use.

## Remarks:
A change to CONFIGURATION_SETTINGS also removes the override of the same key. Otherwise a player who has started the game with an option on the command line couldn't change that setting in a menu.

An exception is thrown if the key is empty or longer than 1000 characters.
