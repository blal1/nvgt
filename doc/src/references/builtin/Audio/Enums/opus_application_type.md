# opus_application_type
This is a list of the uses that an audio_opus_encoder can be set up for, used with its `application` property, or an opus_packet_encoder, where it is given to the constructor.

* OPUS_APPLICATION_VOIP: voice chat, favoring the clarity of speech. This is the default of an opus_packet_encoder.
* OPUS_APPLICATION_AUDIO: music and general audio, favoring faithfulness to the input. This is the default of an audio_opus_encoder.
* OPUS_APPLICATION_RESTRICTED_LOWDELAY: the lowest possible delay, at some cost to quality.
