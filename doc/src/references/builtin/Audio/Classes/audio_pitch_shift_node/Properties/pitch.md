# pitch
The pitch as a multiplier, where 1 leaves it unchanged, 2 is an octave higher and 0.5 an octave lower.

`float audio_pitch_shift_node::pitch;`

## Remarks:
The default is 1, and values are limited to between 0.25 and 4. This is a multiplier in every engine, also in the default one, where the pitch of sounds is a percentage.

To move by musical semitones, use 2 to the power of the number of semitones divided by 12, so `pow(2, 3 / 12.0)` is three semitones higher.

When the pitch is raised, frequencies that would end up above half of the engine's sample rate can be heard as faint noise. If this disturbs, remove them first with an audio_low_pass_filter in front of the node.
