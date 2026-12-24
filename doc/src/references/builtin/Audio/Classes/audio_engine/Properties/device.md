# device
The index of the output device that the engine plays to, or -1 if it can't be determined or the engine has no device.

`const int audio_engine::device;`

## Remarks:
The list of devices is in the `sound_output_devices` property. Change the device with `set_device()`.
