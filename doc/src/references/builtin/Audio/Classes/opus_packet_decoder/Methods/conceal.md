# conceal
Make up audio for a lost packet by continuing what came before it.

`float[]@ opus_packet_decoder::conceal(float duration = 0);`

## Arguments:
* float duration = 0: how many milliseconds are missing, up to 120 and rounded up to a multiple of 2.5. 0 stands for the length of the last packet that was decoded, or 20 ms if there was none.

## Returns:
float[]@: audio to play in place of the lost packet, or an empty array if the duration is not valid.

## Remarks:
This hides the loss of a packet or two quite well. When called repeatedly the audio fades to silence.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.
