{% if flag? :linux %}
@[Link(ldflags: "-ldl -lpthread -lm -lminiaudio -logg -lvorbis -lvorbisenc -lvorbisfile #{__DIR__}/shim/libaudio.a")]
{% elsif flag? :windows %}
@[Link(ldflags: "#{__DIR__}/shim/audio.lib")]
{% end %}
lib LibMiniaudio
  type AudioDevice = Void*
  type AudioGroup = Void*
  type AudioSound = Void*
  type AudioWaveform = Void*

  enum Result : LibC::Int32T
    Success = 0
    Error = -1
    InvalidArgs = -2
    InvalidOperation = -3
    OutOfMemory = -4
    FileNotFound = -5
    InvalidFile = -6
    NoBackend = -7
    DeviceError = -8
  end

  enum LogLevel : LibC::Int32T
    Error = 1
    Warning = 2
    Info = 3
    Debug = 4
  end

  @[Flags]
  enum SoundFlags : LibC::UInt32T
    None = 0
    Stream = (1 << 0)
    NoSpatialization = (1 << 1)
    Looping = (1 << 2)
  end

  enum AttenuationModel : LibC::Int32T
    None
    Inverse
    Linear
    Exponential
  end

  enum WaveformType : LibC::Int32T
    Sine
    Square
    Triangle
    Sawtooth
  end

  struct Vec3
    x : LibC::Float
    y : LibC::Float
    z : LibC::Float
  end

  struct DeviceConfig
    struct_size : LibC::UInt32T # Shoud ALWAYS be the size of the struct
    listener_count : LibC::UInt32T
    sample_rate : LibC::UInt32T
    channels : LibC::UInt32T
  end

  fun device_create(config : DeviceConfig*, device : AudioDevice*) : Result
  fun device_destroy(device : AudioDevice) : Void
  fun device_shutdown() : Void
  fun device_set_master_volume(device : AudioDevice, volume : LibC::Float) : Void
  fun device_get_master_volume(device : AudioDevice) : LibC::Float
  fun device_get_sample_rate(device : AudioDevice) : LibC::UInt32T
  fun device_get_channels(device : AudioDevice) : LibC::UInt32T
  fun device_get_listener_count(device : AudioDevice) : LibC::UInt32T
  fun device_play_sound(device : AudioDevice, path : LibC::Char*) : Result

  fun device_listener_set_position(device : AudioDevice, index : LibC::UInt32T, position : Vec3) : Void
  fun device_listener_get_position(device : AudioDevice, index : LibC::UInt32T) : Vec3
  fun device_listener_set_direction(device : AudioDevice, index : LibC::UInt32T, direction : Vec3) : Void
  fun device_listener_get_direction(device : AudioDevice, index : LibC::UInt32T) : Vec3
  fun device_listener_set_world_up(device : AudioDevice, index : LibC::UInt32T, up : Vec3) : Void
  fun device_listener_get_world_up(device : AudioDevice, index : LibC::UInt32T) : Vec3
  fun device_listener_set_cone(device : AudioDevice, index : LibC::UInt32T, inner_angle : LibC::Float, outer_angle : LibC::Float, outer_gain : LibC::Float) : Void
  fun device_listener_get_cone(device : AudioDevice, index : LibC::UInt32T, inner_angle : LibC::Float*, outer_angle : LibC::Float*, outer_gain : LibC::Float*) : Void

  fun group_create(device : AudioDevice, parent : AudioGroup, out_group : AudioGroup*) : Result
  fun group_destroy(group : AudioGroup) : Void
  fun group_retain(group : AudioGroup) : Void
  fun group_play(group : AudioGroup) : Result
  fun group_stop(group : AudioGroup) : Result
  fun group_stop_with_fade(group : AudioGroup, milliseconds : LibC::UInt64T) : Result
  fun group_is_playing(group : AudioGroup) : LibC::Int
  fun group_set_volume(group : AudioGroup, volume : LibC::Float) : Void
  fun group_get_volume(group : AudioGroup) : LibC::Float
  fun group_set_pan(group : AudioGroup, pan : LibC::Float) : Void
  fun group_get_pan(group : AudioGroup) : LibC::Float
  fun group_set_pitch(group : AudioGroup, pitch : LibC::Float) : Void
  fun group_get_pitch(group : AudioGroup) : LibC::Float
  fun group_set_fade(group : AudioGroup, begin_volume : LibC::Float, end_volume : LibC::Float, milliseconds : LibC::UInt64T) : Void
  fun group_play_sound(group : AudioGroup, path : LibC::Char*) : Result

  fun sound_create(device : AudioDevice, path : LibC::Char*, flags : SoundFlags, out_sound : AudioSound*) : Result
  fun sound_create_in_group(group : AudioGroup, path : LibC::Char*, flags : SoundFlags, out_sound : AudioSound*) : Result
  fun sound_destroy(sound : AudioSound) : Void
  fun sound_play(sound : AudioSound) : Result
  fun sound_stop(sound : AudioSound) : Result
  fun sound_stop_with_fade(sound : AudioSound, milliseconds : LibC::UInt64T) : Result
  fun sound_play_one_shot(sound : AudioSound) : Result
  fun sound_set_group(sound : AudioSound, group : AudioGroup) : Result
  fun sound_get_group(sound : AudioSound) : AudioGroup
  fun sound_seek(sound : AudioSound, milliseconds : LibC::UInt64T) : Result
  fun sound_get_duration_seconds(sound : AudioSound) : LibC::Float
  fun sound_get_cursor_seconds(sound : AudioSound) : LibC::Float
  fun sound_is_playing(sound : AudioSound) : LibC::Int
  fun sound_is_at_end(sound : AudioSound) : LibC::Int
  fun sound_set_looping(sound : AudioSound, looping : LibC::Int) : Void
  fun sound_is_looping(sound : AudioSound) : LibC::Int
  fun sound_set_volume(sound : AudioSound, volume : LibC::Float) : Void
  fun sound_get_volume(sound : AudioSound) : LibC::Float
  fun sound_set_pan(sound : AudioSound, pan : LibC::Float) : Void
  fun sound_get_pan(sound : AudioSound) : LibC::Float
  fun sound_set_pitch(sound : AudioSound, pitch : LibC::Float) : Void
  fun sound_get_pitch(sound : AudioSound) : LibC::Float
  fun sound_set_fade(sound : AudioSound, begin_volume : LibC::Float, end_volume : LibC::Float, milliseconds : LibC::UInt64T) : Void
  fun sound_schedule_start(sound : AudioSound, milliseconds : LibC::Float) : Void
  fun sound_schedule_stop(sound : AudioSound, milliseconds : LibC::Float) : Void
  fun sound_set_pinned_listener(sound : AudioSound, listener : LibC::UInt32T) : Void
  fun sound_get_pinned_listener(sound : AudioSound) : LibC::UInt32T
  fun sound_set_position(sound : AudioSound, position : Vec3) : Void
  fun sound_get_position(sound : AudioSound) : Vec3
  fun sound_set_direction(sound : AudioSound, direction : Vec3) : Void
  fun sound_get_direction(sound : AudioSound) : Vec3
  fun sound_set_velocity(sound : AudioSound, velocity : Vec3) : Void
  fun sound_get_velocity(sound : AudioSound) : Vec3
  fun sound_set_cone(sound : AudioSound, inner_angle : LibC::Float, outer_angle : LibC::Float, outer_gain : LibC::Float) : Void
  fun sound_get_cone(sound : AudioSound, inner_angle : LibC::Float*, outer_angle : LibC::Float*, outer_gain : LibC::Float*) : Void
  fun sound_set_attenuation_model(sound : AudioSound, model : AttenuationModel) : Void
  fun sound_get_attenuation_model(sound : AudioSound) : AttenuationModel
  fun sound_set_rolloff(sound : AudioSound, rolloff : LibC::Float) : Void
  fun sound_get_rolloff(sound : AudioSound) : LibC::Float
  fun sound_set_min_gain(sound : AudioSound, min_gain : LibC::Float) : Void
  fun sound_get_min_gain(sound : AudioSound) : LibC::Float
  fun sound_set_max_gain(sound : AudioSound, max_gain : LibC::Float) : Void
  fun sound_get_max_gain(sound : AudioSound) : LibC::Float
  fun sound_set_min_distance(sound : AudioSound, min_distance : LibC::Float) : Void
  fun sound_get_min_distance(sound : AudioSound) : LibC::Float
  fun sound_set_max_distance(sound : AudioSound, max_distance : LibC::Float) : Void
  fun sound_get_max_distance(sound : AudioSound) : LibC::Float
  fun sound_set_doppler_factor(sound : AudioSound, doppler_factor : LibC::Float) : Void
  fun sound_get_doppler_factor(sound : AudioSound) : LibC::Float

  fun waveform_create(device : AudioDevice, type : WaveformType, amplitude : LibC::Float, frequency : LibC::Float, out_waveform : AudioWaveform*) : Result
  fun waveform_create_in_group(group : AudioGroup, type : WaveformType, amplitude : LibC::Float, frequency : LibC::Float, out_waveform : AudioWaveform*) : Result
  fun waveform_set_group(waveform : AudioWaveform, group : AudioGroup) : Result
  fun waveform_get_group(waveform : AudioWaveform) : AudioGroup
  fun waveform_destroy(waveform : AudioWaveform) : Void
  fun waveform_start(waveform : AudioWaveform) : Result
  fun waveform_stop(waveform : AudioWaveform) : Result
  fun waveform_is_playing(waveform : AudioWaveform) : LibC::Int
  fun waveform_set_type(waveform : AudioWaveform, type : WaveformType) : Void
  fun waveform_get_type(waveform : AudioWaveform) : WaveformType
  fun waveform_set_amplitude(waveform : AudioWaveform, amplitude : LibC::Float) : Void
  fun waveform_get_amplitude(waveform : AudioWaveform) : LibC::Float
  fun waveform_set_frequency(waveform : AudioWaveform, frequency : LibC::Float) : Void
  fun waveform_get_frequency(waveform : AudioWaveform) : LibC::Float
end
