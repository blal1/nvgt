# audio_wav_encoder_flags
This is a list of the sample formats that an audio_wav_encoder can write, passed to `audio_encoder::open()`.

* AUDIO_ENCODER_WAV_U8: 8 bit, which is small but noisy.
* AUDIO_ENCODER_WAV_S16: 16 bit, CD quality and the most widely supported. This is the default.
* AUDIO_ENCODER_WAV_S24: 24 bit.
* AUDIO_ENCODER_WAV_S32: 32 bit integer.
* AUDIO_ENCODER_WAV_F32: 32 bit floating point, which keeps NVGT's audio exactly.

Choose one and combine it with any of the audio_encoder_flags, for example `AUDIO_ENCODER_WAV_F32 | AUDIO_ENCODER_OVERWRITE`.

## Remarks:
When flags are given to an audio_wav_encoder, one of these must be among them, otherwise `open()` throws an exception. AUDIO_ENCODER_DEFAULTS on its own is fine, as it includes AUDIO_ENCODER_WAV_S16.
