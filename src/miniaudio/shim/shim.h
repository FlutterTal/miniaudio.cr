#include <stdint.h>

#if defined(_WIN32) || defined(__CYGWIN__)
#  define CALL __cdecl
#  define API __declspec(dllexport)
#elif defined(__GNUC__) && __GNUC__ >= 4
#  define CALL
#  define API __attribute__((visibility("default")))
#else
#  define CALL
#  define API
#endif

typedef struct vec3 {
    float x;
    float y;
    float z;
} vec3;

typedef struct audio_device audio_device;
typedef struct audio_group audio_group;
typedef struct audio_sound audio_sound;
typedef struct audio_waveform audio_waveform;

typedef int32_t result;
#define RESULT_SUCCESS              0
#define RESULT_ERROR                -1
#define RESULT_INVALID_ARGS         -2
#define RESULT_INVALID_OPERATION    -3
#define RESULT_OUT_OF_MEMORY        -4
#define RESULT_FILE_NOT_FOUND       -5
#define RESULT_INVALID_FILE         -6
#define RESULT_NO_BACKEND           -7
#define RESULT_DEVICE_ERROR         -8

API const char * CALL result_to_string(result result);

typedef int32_t log_level;
#define LOG_LEVEL_ERROR     1
#define LOG_LEVEL_WARNING   2
#define LOG_LEVEL_INFO      3
#define LOG_LEVEL_DEBUG     4

typedef void (CALL *log_proc)(void * user_data, log_level level, const char * message);

API void CALL set_log_callback(log_proc callback, void * user_data);

#define MAX_LISTENERS 4

typedef struct device_config {
    uint32_t struct_size;
    uint32_t listener_count;
    uint32_t sample_rate;
    uint32_t channels;
} device_config;

static inline device_config device_config_init() {
    device_config config;
    config.struct_size = sizeof(device_config);
    config.listener_count = 0;
    config.sample_rate = 0;
    config.channels = 0;
    return config;
}

API result CALL device_create(const device_config * config, audio_device ** out_device);
API void CALL device_destroy(audio_device * device);
API void CALL device_shutdown();
API void CALL device_set_master_volume(audio_device * device, float volume);
API float CALL device_get_master_volume(audio_device * device);
API uint32_t CALL device_get_sample_rate(audio_device * device);
API uint32_t CALL device_get_channels(audio_device * device);
API uint32_t CALL device_get_listener_count(audio_device * device);
API result CALL device_play_sound(audio_device * device, const char * path);

API void CALL device_listener_set_position(audio_device * device, uint32_t index, vec3 position);
API vec3 CALL device_listener_get_position(audio_device * device, uint32_t index);
API void CALL device_listener_set_direction(audio_device * device, uint32_t index, vec3 direction);
API vec3 CALL device_listener_get_direction(audio_device * device, uint32_t index);
API void CALL device_listener_set_world_up(audio_device * device, uint32_t index, vec3 up);
API vec3 CALL device_listener_get_world_up(audio_device * device, uint32_t index);
API void CALL device_listener_set_cone(audio_device * device, uint32_t index, float inner_angle, float outer_angle, float outer_gain);
API void CALL device_listener_get_cone(audio_device * device, uint32_t index, float * inner_angle, float * outer_angle, float * outer_gain);

API result CALL group_create(audio_device * device, audio_group * parent, audio_group ** out_group);
API void CALL group_destroy(audio_group * group);
API void CALL group_retain(audio_group * group);
API result CALL group_play(audio_group * group);
API result CALL group_stop(audio_group * group);
API result CALL group_stop_with_fade(audio_group * group, uint64_t milliseconds);
API int CALL group_is_playing(audio_group * group);
API void CALL group_set_volume(audio_group * group, float volume);
API float CALL group_get_volume(audio_group * group);
API void CALL group_set_pan(audio_group * group, float pan);
API float CALL group_get_pan(audio_group * group);
API void CALL group_set_pitch(audio_group * group, float pitch);
API float CALL group_get_pitch(audio_group * group);
API void CALL group_set_fade(audio_group * group, float begin_volume, float end_volume, uint64_t milliseconds);
API result CALL group_play_sound(audio_group * group, const char * path);

typedef uint32_t sound_flags;
#define SOUND_FLAG_NONE                 0x0u
#define SOUND_FLAG_STREAM               0x1u
#define SOUND_FLAG_NO_SPATIALIZATION    0x2u
#define SOUND_FLAG_LOOPING              0x4u
#define SOUND_FLAG_MUSIC                (SOUND_FLAG_STREAM | SOUND_FLAG_NO_SPATIALIZATION)

typedef int32_t attenuation_model;
#define ATTENUATION_MODEL_NONE          0
#define ATTENUATION_MODEL_INVERSE       1
#define ATTENUATION_MODEL_LINEAR        2
#define ATTENUATION_MODEL_EXPONENTIAL   3

#define LISTENER_CLOSEST    0xFFFFFFFFu

API result CALL sound_create(audio_device * device, const char * path, sound_flags flags, audio_sound ** out_sound);
API result CALL sound_create_in_group(audio_group * group, const char * path, sound_flags flags, audio_sound ** out_sound);
API void CALL sound_destroy(audio_sound * sound);
API result CALL sound_play(audio_sound * sound);
API result CALL sound_stop(audio_sound * sound);
API result CALL sound_stop_with_fade(audio_sound * sound, uint64_t milliseconds);
API result CALL sound_play_one_shot(audio_sound * sound);
API result CALL sound_set_group(audio_sound * sound, audio_group * group);
API audio_group * CALL sound_get_group(audio_sound * sound);
API result CALL sound_seek(audio_sound * sound, uint64_t milliseconds);
API float CALL sound_get_duration_seconds(audio_sound * sound);
API float CALL sound_get_cursor_seconds(audio_sound * sound);
API int CALL sound_is_playing(audio_sound * sound);
API int CALL sound_is_at_end(audio_sound * sound);
API void CALL sound_set_looping(audio_sound * sound, int looping);
API int CALL sound_is_looping(audio_sound * sound);
API void CALL sound_set_volume(audio_sound * sound, float volume);
API float CALL sound_get_volume(audio_sound * sound);
API void CALL sound_set_pan(audio_sound * sound, float pan);
API float CALL sound_get_pan(audio_sound * sound);
API void CALL sound_set_pitch(audio_sound * sound, float pitch);
API float CALL sound_get_pitch(audio_sound * sound);
API void CALL sound_set_fade(audio_sound * sound, float begin_volume, float end_volume, uint64_t milliseconds);
API void CALL sound_schedule_start(audio_sound * sound, uint64_t milliseconds);
API void CALL sound_schedule_stop(audio_sound * sound, uint64_t milliseconds);
API void CALL sound_set_pinned_listener(audio_sound * sound, uint32_t listener);
API uint32_t CALL sound_get_pinned_listener(audio_sound * sound);
API void CALL sound_set_position(audio_sound * sound, vec3 position);
API vec3 CALL sound_get_position(audio_sound * sound);
API void CALL sound_set_direction(audio_sound * sound, vec3 direction);
API vec3 CALL sound_get_direction(audio_sound * sound);
API void CALL sound_set_velocity(audio_sound * sound, vec3 velocity);
API vec3 CALL sound_get_velocity(audio_sound * sound);
API void CALL sound_set_cone(audio_sound * sound, float inner_angle, float outer_angle, float outer_gain);
API void CALL sound_get_cone(audio_sound * sound, float * inner_angle, float * outer_angle, float * outer_gain);
API void CALL sound_set_attenuation_model(audio_sound * sound, attenuation_model model);
API attenuation_model CALL sound_get_attenuation_model(audio_sound * sound);
API void CALL sound_set_rolloff(audio_sound * sound, float rolloff);
API float CALL sound_get_rolloff(audio_sound * sound);
API void CALL sound_set_min_gain(audio_sound * sound, float min_gain);
API float CALL sound_get_min_gain(audio_sound * sound);
API void CALL sound_set_max_gain(audio_sound * sound, float max_gain);
API float CALL sound_get_max_gain(audio_sound * sound);
API void CALL sound_set_min_distance(audio_sound * sound, float min_distance);
API float CALL sound_get_min_distance(audio_sound * sound);
API void CALL sound_set_max_distance(audio_sound * sound, float max_distance);
API float CALL sound_get_max_distance(audio_sound * sound);
API void CALL sound_set_doppler_factor(audio_sound * sound, float doppler_factor);
API float CALL sound_get_doppler_factor(audio_sound * sound);

typedef int32_t waveform_type;
#define WAVEFORM_TYPE_SINE      0
#define WAVEFORM_TYPE_SQUARE    1
#define WAVEFORM_TYPE_TRIANGLE  2
#define WAVEFORM_TYPE_SAWTOOTH  3

API result CALL waveform_create(audio_device * device, waveform_type type, float amplitude, float frequency, audio_waveform ** out_waveform);
API result CALL waveform_create_in_group(audio_group * group, waveform_type type, float amplitude, float frequency, audio_waveform ** out_waveform);
API result CALL waveform_set_group(audio_waveform * waveform, audio_group * group);
API audio_group * CALL waveform_get_group(audio_waveform * waveform);
API void CALL waveform_destroy(audio_waveform * waveform);
API result CALL waveform_start(audio_waveform * waveform);
API result CALL waveform_stop(audio_waveform * waveform);
API int CALL waveform_is_playing(audio_waveform * waveform);
API void CALL waveform_set_type(audio_waveform * waveform, waveform_type type);
API waveform_type CALL waveform_get_type(audio_waveform * waveform);
API void CALL waveform_set_amplitude(audio_waveform * waveform, float amplitude);
API float CALL waveform_get_amplitude(audio_waveform * waveform);
API void CALL waveform_set_frequency(audio_waveform * waveform, float frequency);
API float CALL waveform_get_frequency(audio_waveform * waveform);
