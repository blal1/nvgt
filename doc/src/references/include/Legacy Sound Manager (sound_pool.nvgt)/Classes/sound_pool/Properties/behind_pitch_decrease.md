# behind_pitch_decrease
How much the pitch of a sound is lowered when it is behind the listener, in percent of the original pitch. The default is 0.25.

`float sound_pool::behind_pitch_decrease;`

## Remarks:
A small drop in pitch makes it easier to tell front from back, particularly without HRTF. The decrease is also applied to sounds below the listener, so a sound that is both behind and below is lowered twice. Set this to 0 to turn it off.

Each sound keeps the value that this property had when the sound was played.
