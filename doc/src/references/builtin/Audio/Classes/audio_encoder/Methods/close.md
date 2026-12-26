# close
Finish encoding, writing anything still waiting and completing the file.

`bool audio_encoder::close();`

## Returns:
bool: true if the encoder was closed.

## Remarks:
A file isn't complete until the encoder is closed, so close it before using the file. This also happens when the encoder is destroyed.

This method returns true even if some of the audio couldn't be written, such as when the disk is full. In that case the `write_failed` property is true, and `get_last_error()` and `get_last_error_text()` tell you why, also if it happened earlier in the audio thread.

A stream that you gave to `open()` stays open, and may still hold the last part of the data. Close it as well, and look at `get_last_error()` afterwards.
