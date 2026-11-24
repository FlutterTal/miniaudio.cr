{% if flag? :linux %}
@[Link("miniaudio", ldflags: "-ldl -lpthread -lm")]
{% elsif flag? :bsd %}
@[Link("miniaudio", ldflags: "-lpthread -lm")]
{% else %}
@[Link("miniaudio")]
{% end %}
lib LibMiniaudio
  alias Channel = UInt8
  alias DeviceDataProc = (Device*, Void*, Void*, LibC::UInt32T) -> Void

  enum LogLevel
    Debug = 4
    Into = 3
    Warning = 2
    Error = 1
  end

  enum ChannelPosition
    None
    Mono
    FrontLeft
    FrontRight
    FrontCenter
    LFE
    BackLeft
    BackRight
    FrontLeftCenter
    FrontRightCenter
    BackCenter
    SideLeft
    SideRight
    TopCenter
    TopFrontLeft
    TopFrontCenter
    TopFrontRight
    TopBackLeft
    TopBackCenter
    TopBackRight
    Aux0
    Aux1
    Aux2
    Aux3
    Aux4
    Aux5
    Aux6
    Aux7
    Aux8
    Aux9
    Aux10
    Aux11
    Aux12
    Aux13
    Aux14
    Aux15
    Aux16
    Aux17
    Aux18
    Aux19
    Aux20
    Aux21
    Aux22
    Aux23
    Aux24
    Aux25
    Aux26
    Aux27
    Aux28
    Aux29
    Aux30
    Aux31
  end

  enum Result
    Success = 0
    Error = -1
    InvalidArgs = -2
    InvalidOperation = -3
    OutOfMemory = -4
    OutOfRange = -5
    AccessDenied = -6
    DoesNotExist = -7
    AlreadyExists = -8
    TooManyOpenFiles = -9
    InvalidFile = -10
    TooBig = -11
    PathTooLong = -12
    NameTooLong = -13
    NotDirectory = -14
    IsDirectory = -15
    DirectoryNotEmpty = -16
    AtEnd = -17
    NoSpace = -18
    Busy = -19
    IoError = -20
    Interrupt = -21
    Unavailable = -22
    AlreadyInUse = -23
    BadAddress = -24
    BadSeek = -25
    BadPipe = -26
    Deadlock = -27
    TooManyLinks = -28
    NotImplemented = -29
    NoMessage = -30
    BadMessage = -31
    NoDataAvailable = -32
    InvalidData = -33
    Timeout = -34
    NoNetwork = -35
    NotUnique = -36
    NotSocket = -37
    NoAddress = -38
    BadProtocol = -39
    ProtocolUnavailable = -40
    ProtocolNotSupported = -41
    ProtocolFamilyNotSupported = -42
    AddressFamilyNotSupported = -43
    SocketNotSupported = -44
    ConnectionReset = -45
    AlreadyConnected = -46
    NotConnected = -47
    ConnectionRefused = -48
    NoHost = -49
    InProgress = -50
    Cancelled = -51
    MemoryAlreadyMapped = -52

    CRCMismatch = -100

    FormatNotSupported = -200
    DeviceTypeNotSupported = -201
    ShareModeNotSupported = -202
    NoBackend = -203
    NoDevice = -204
    ApiNotFound = -205
    InvalidDeviceConfig = -206
    Loop = -207
    BackendNotEnabled = -208

    DeviceNotInitialized = -300
    DeviceAlreadyInitialized = -301
    DeviceNotStarted = -302
    DeviceNotStopped = -303

    FailedToInitBackend = -400
    FailedToOpenBackendDevice = -401
    FailedToStartBackendDevice = -402
    FailedToStopBackendDevice = -403
  end

  enum StreamFormat
    Pcm = 0
  end

  enum StreamLayout
    Interleaved = 0
    Deinterleaved
  end

  enum DitherMode
    None = 0
    Rectangle
    Triangle
  end

  enum Format
    Unknown = 0
    U8 = 1
    S16 = 2
    S24 = 3
    S32 = 4
    F32 = 5
  end

  enum StandardSampleRate
    SampleRate48000 = 48000
    SampleRate44100 = 44100

    SampleRate32000 = 32000
    SampleRate24000 = 24000
    SampleRate22050 = 22050

    SampleRate88200 = 88200
    SampleRate96000 = 96000
    SampleRate176400 = 176400
    SampleRate192000 = 192000

    SampleRate16000 = 16000
    SampleRate11025 = 11025
    SampleRate8000 = 8000
  end

  enum MixMode
    Rectangular = 0
    Simple
    CustomWeights
  end

  enum StandardChannelMap
    Microsoft
    Alsa
    Rfc2551
    Flac
    Vorbis
    Sound4
    Sndio
    Webaudio = Flac
  end

  enum PerformanceProfile
    LowLatency = 0
    Conservative
  end

  @[Flags]
  enum SoundFlags
    Stream = 1 << 0
    Decode = 1 << 1
    Async = 1 << 2
    WaitInit = 1 << 3
    UnknownLength = 1 << 4
    Looping = 1 << 5

    # Sound specific flags
    NoDefaultAttachment = 1 << 12
    NoPitch = 1 << 13
    NoSpacialization = 1 << 14
  end

  enum Positioning
    Absolute
    Relative
  end

  enum AttenuationModel
    None
    Inverse
    Linear
    Exponential
  end

  union DeviceId
    wasapi : UInt16[64]
    dsound : UInt8[16]
    winmm : LibC::UInt32T
    alsa : LibC::Char[256]
    pulse : LibC::Char[256]
    jack : LibC::Int32T
    coreaudio : LibC::Char[256]
    sndio : LibC::Char[256]
    audio4 : LibC::Char[256]
    oss : LibC::Char[64]
    aaudio : LibC::Int32T
    opensl : LibC::UInt32T
    webaudio : LibC::Char[32]
    nullbackend : LibC::Int32T
  end

  type DataSource = Void
  type Engine = Void
  type Sound = Void
  type DataSourceBase = Void
  type ResourceManager = Void
  type Context = Void
  type Device = Void
  type SoundGroup = Void

  struct DataSourceVtable
    on_read : (DataSource*, Void*, LibC::UInt64T, LibC::UInt64T*) -> Result
    on_seek : (DataSource*, LibC::UInt64T) -> Result
    on_get_data_format : (DataSource*, Format*, LibC::UInt32T*, LibC::UInt32T*, Channel*, LibC::UInt32T) -> Result
    on_get_cursor : (DataSource*, LibC::UInt64T*) -> Result
    on_get_length : (DataSource*, LibC::UInt64T*) -> Result
    on_set_looping : (DataSource*, LibC::Int32T) -> Result
    flags : LibC::UInt32T
  end

  struct DataSourceConfig
    vtable : DataSourceVtable*
  end

  struct EngineConfig
    resource_manager : ResourceManager*
    context : Context*
    device : Device*
    playback_device_id : DeviceId*
    data_callback : DeviceDataProc*
    # More
    listener_count : LibC::UInt32T
    channels : LibC::UInt32T
    sample_rate : LibC::UInt32T
    period_size_in_frames : LibC::UInt32T
    period_size_in_milliseconds : LibC::UInt32T
    gain_smooth_time_in_frames : LibC::UInt32T
    gain_smooth_time_in_milliseconds : LibC::UInt32T
    default_volume_smooth_time_in_pcm_frames : LibC::UInt32T
    pre_mix_stack_size_in_bytes : LibC::UInt32T
    # Callback
    no_auto_start : LibC::Int32T
    no_device : LibC::Int32T
    # More
  end

  struct Fence
    counter : LibC::UInt32T
  end

  fun data_source_init = ma_data_source_init(config : DataSourceConfig*, data_source : DataSource*) : Result
  fun data_source_uninit = ma_data_source_uninit(data_source : DataSource*) : Void
  fun data_source_read_pcm_frames = ma_data_source_read_pcm_frames(data_source : DataSource*, frames_out : Void*, frame_count : LibC::UInt64T, frames_read : LibC::UInt64T*) : Result
  fun data_source_seek_to_pcm_frame = ma_data_source_seek_to_pcm_frame(data_source : DataSource*, frame_index : LibC::UInt64T) : Result
  fun data_source_get_length_in_pcm_frames = ma_data_source_get_length_in_pcm_frames(data_source : DataSource*, length : LibC::UInt64T*) : Result
  fun data_source_get_cursor_in_pcm_frames = ma_data_source_get_cursor_in_pcm_frames(data_source : DataSource*, cursor : LibC::UInt64T*) : Result
  fun data_source_get_data_format = ma_data_source_get_data_format(data_source : DataSource*, format : Format*, channels : LibC::UInt32T*, sample_rate : LibC::UInt32T*, channel_map : Channel*, channel_map_cap : LibC::UInt32T) : Result
  fun data_source_set_range_in_pcm_frames = ma_data_source_set_range_in_pcm_frames(data_source : DataSource*, range_beg_in_frames : LibC::UInt64T, range_end_in_frames : LibC::UInt64T) : Result
  fun data_source_set_loop_point_in_pcm_frames = ma_data_source_set_loop_point_in_pcm_frames(data_source : DataSource*, loop_beg_in_frames : LibC::UInt64T, loop_end_in_frames : LibC::UInt64T) : Result
  fun data_source_set_next = ma_data_source_set_next(data_source : DataSource*, next_data_source : DataSource*) : Result

  fun engine_config_init = ma_engine_config_init() : EngineConfig
  fun engine_init = ma_engine_init(config : EngineConfig*, engine : Engine*) : Result
  fun engine_uninit = ma_engine_uninit(engine : Engine*) : Void
  fun engine_read_pcm_frames = ma_engine_read_pcm_frames(engine : Engine*, frames_out : Void*, frame_count : LibC::UInt64T, frames_read : LibC::UInt64T*) : Result
  fun engine_start = ma_engine_start(engine : Engine*) : Result
  fun engine_stop = ma_engine_stop(engine : Engine*) : Result
  fun engine_listener_set_position = ma_engine_listener_set_position(engine : Engine*, listener_index : LibC::UInt32T, x : LibC::Float, y : LibC::Float, z : LibC::Float) : Void
  fun engine_listener_set_direction = ma_engine_listener_set_direction(engine : Engine*, listener_index : LibC::UInt32T, x : LibC::Float, y : LibC::Float, z : LibC::Float) : Void
  fun engine_listener_set_world_up = ma_engine_listener_set_world_up(engine : Engine*, listener_index : LibC::UInt32T, x : LibC::Float, y : LibC::Float, z : LibC::Float) : Void
  fun engine_listener_set_cone = ma_engine_listener_set_cone(engine : Engine*, listener_index : LibC::UInt32T, inner_angle_in_radians : LibC::Float, outer_angle_in_radians : LibC::Float, outer_gain : LibC::Float) : Void
  fun engine_play_sound = ma_engine_play_sound(engine : Engine*, file_path : LibC::Char*, group : SoundGroup*) : Result

  fun sound_init_from_file = ma_sound_init_from_file(engine : Engine*, file_path : LibC::Char*, flags : SoundFlags, group : SoundGroup*, done_fence : Fence*, sound : Sound*) : Result
  fun sound_init_from_data_source = ma_sound_init_from_data_source(engine : Engine*, data_source : DataSource*, flags : SoundFlags, group : SoundGroup*, sound : Sound*) : Result
  fun sound_uninit = ma_sound_uninit(sound : Sound*) : Void
  fun sound_set_spatialization_enabled = ma_sound_set_spatialization_enabled(sound : Sound*, enabled : LibC::Int32T) : Void
  fun sound_set_pinned_listener_index = ma_sound_set_pinned_listener_index(sound : Sound*, listener_index : LibC::UInt32T) : Void
  fun sound_set_positioning = ma_sound_set_positioning(sound : Sound*, positioning : Positioning) : Void
  fun sound_set_position = ma_sound_set_position(sound : Sound*, x : LibC::Float, y : LibC::Float, z : LibC::Float) : Void
  fun sound_set_direction = ma_sound_set_direction(sound : Sound*, x : LibC::Float, y : LibC::Float, z : LibC::Float) : Void
  fun sound_set_cone = ma_sound_set_cone(sound : Sound*, inner_angle_in_radians : LibC::Float, outer_angle_in_radians : LibC::Float, outer_gain : LibC::Float) : Void
  fun sound_set_velocity = ma_sound_set_velocity(sound : Sound*, x : LibC::Float, y : LibC::Float, z : LibC::Float) : Void
  fun sound_set_attenuation_model = ma_sound_set_attenuation_model(sound : Sound*, attenuation_model : AttenuationModel) : Void
  fun sound_set_rolloff = ma_sound_set_rolloff(sound : Sound*, rolloff : LibC::Float) : Void
  fun sound_set_min_gain = ma_sound_set_min_gain(sound : Sound*, min_gain : LibC::Float) : Void
  fun sound_set_max_gain = ma_sound_set_max_gain(sound : Sound*, max_gain : LibC::Float) : Void
  fun sound_set_min_distance = ma_sound_set_min_distance(sound : Sound*, min_distance : LibC::Float) : Void
  fun sound_set_max_distance = ma_sound_set_max_distance(sound : Sound*, max_distance : LibC::Float) : Void
  fun sound_set_doppler_factor = ma_sound_set_doppler_factor(sound : Sound*, doppler_factor : LibC::Float) : Void
  fun sound_set_fade_in_milliseconds = ma_sound_set_fade_in_milliseconds(sound : Sound*, volume_beg : LibC::Float, volume_end : LibC::Float, fade_length_in_milliseconds : LibC::UInt64T) : Void
  fun sound_set_start_time_in_pcm_frames = ma_sound_set_start_time_in_pcm_frames(sound : Sound*, absolute_global_time_in_frames : LibC::UInt64T) : Void
  fun sound_set_sop_time_in_pcm_frames = ma_sound_set_stop_time_in_pcm_frames(sound : Sound*, absolute_global_time_in_frames : LibC::UInt64T) : Void
  fun sound_seek_to_pcm_frame = ma_sound_seek_to_pcm_frame(sound : Sound*, frame_index : LibC::UInt64T) : Result
  fun sound_get_data_format = ma_sound_get_data_format(sound : Sound*, format : Format*, channels : LibC::UInt32T*, sample_rate : LibC::UInt32T*, channel_map : Channel*, channel_map_cap : LibC::UInt32T) : Result
  fun sound_get_cursor_in_pcm_frames = ma_sound_get_cursor_in_pcm_frames(sound : Sound*, cursor : LibC::UInt64T*) : Result
  fun sound_get_length_in_pcm_frames = ma_sound_get_length_in_pcm_frames(sound : Sound*, length : LibC::UInt64T*) : Result
  fun sound_is_playing = ma_sound_is_playing(sound : Sound*) : LibC::Int32T
  fun sound_is_looping = ma_sound_is_looping(sound : Sound*) : LibC::Int32T
  fun sound_set_looping = ma_sound_set_looping(sound : Sound*, is_looping : LibC::Int32T) : Void

  fun fence_init = ma_fence_init(fence : Fence*) : Result
  fun fence_uninit = ma_fence_uninit(fence : Fence*) : Void
  fun fence_acquire = ma_fence_acquire(fence : Fence*) : Result
  fun fence_release = ma_fence_release(fence : Fence*) : Result
  fun fence_wait = ma_fence_wait(fence : Fence*) : Result
end
