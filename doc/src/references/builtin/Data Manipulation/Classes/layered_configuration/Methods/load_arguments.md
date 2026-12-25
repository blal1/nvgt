# load_arguments
Add settings from the command line to the overrides.

`string[]@ layered_configuration::load_arguments(const string[]&in arguments);`

## Arguments:
* const string[]&in arguments: the arguments, usually the global property ARGS.

## Returns:
string[]@: the arguments that aren't settings, in their original order.

## Remarks:
`--audio.volume=50` sets a value, and `--audio.muted` alone sets it to true. Everything else is returned, as well as all arguments after one that is only `--`.

Any key is accepted. If players shouldn't be able to change something this way, don't read it from the configuration.
