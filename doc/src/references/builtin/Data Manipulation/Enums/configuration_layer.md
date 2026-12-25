# configuration_layer
These are the layers of a layered_configuration, from the lowest to the highest. A setting in a higher layer hides the one with the same key in a lower layer.
* CONFIGURATION_DEFAULTS: values that the game itself provides.
* CONFIGURATION_SETTINGS: the settings of the player, which are saved.
* CONFIGURATION_OVERRIDES: values that are only valid until the program ends, such as those from the command line.
