#define MINIAUDIO_IMPLEMENTATION
#include <miniaudio/miniaudio.h>
#include "shim.h"
#include "miniaudio_libvorbis.h"

void sound_unpin_listener(ma_sound * sound) {
    ma_atomic_exchange_explicit_32(&sound->engineNode.pinnedListenerIndex, MA_LISTENER_INDEX_CLOSEST, ma_atomic_memory_order_release);
}

#if defined(_WIN32)
#include <windows.h>

typedef struct utf8_vfs {
    ma_vfs_callbacks cb;
    ma_default_vfs inner;
} utf8_vfs;
#endif

typedef struct one_shot {
    ma_sound sound;
    audio_group * group;
    struct one_shot * next;
} one_shot;

typedef struct fade_out {
    int active;
    float volume;
} fade_out;

struct audio_device {
    volatile ma_spinlock lock;
    uint32_t ref_count;
    uint32_t listener_count;
    one_shot * one_shots;
    uint32_t one_shot_count;
#if defined(_WIN32)
    utf8_vfs vfs;
#endif
    ma_resource_manager resource_manager;
    ma_engine engine;
};

struct audio_sound {
    audio_device * device;
    audio_group * group;
    fade_out fade_out;
    ma_sound sound;
};

struct audio_group {
    audio_device * device;
    audio_group * parent;
    uint32_t ref_count;
    fade_out fade_out;
    ma_sound_group group;
};

struct audio_waveform {
    audio_device * device;
    audio_group * group;
    ma_waveform waveform;
    ma_data_source_node node;
    waveform_type type;
    float amplitude;
    float frequency;
};

static void free_one_shot(audio_device * device, one_shot ** link) {
    one_shot * shot = *link;
    *link = shot->next;
    device->one_shot_count--;
    ma_sound_uninit(&shot->sound);
    free(shot);
}

void free_one_shots(audio_device * device, audio_group * group, int all) {
    one_shot ** link = &device->one_shots;
    while (*link) {
        if (all || (*link)->group == group) {
            free_one_shot(device, link);
        } else {
            link = &(*link)->next;
        }
    }
}

#if defined(_WIN32)
static wchar_t * utf8_to_wide(const char * path) {
    wchar_t * wide;
    int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, NULL, 0);
    if (length <= 0) {
        return NULL;
    }

    wide = malloc(length * sizeof(wchar_t));
    if (!wide) {
        return NULL;
    }

    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, wide, length) <= 0) {
        free(wide);
        return NULL;
    }

    return wide;
}

static ma_vfs * inner_vfs(ma_vfs * vfs) {
    return &((utf8_vfs *)vfs)->inner;
}

static ma_result vfs_open(ma_vfs * vfs, const char * path, ma_uint32 mode, ma_vfs_file * file) {
    ma_result result;
    wchar_t * wide = utf8_to_wide(path);
    if (!wide) {
        return ma_vfs_open(inner_vfs(vfs), path, mode, file);
    }

    result = ma_vfs_open_w(inner_vfs(vfs), wide, mode, file);
    free(wide);
    return result;
}

static ma_result vfs_open_w(ma_vfs * vfs, const wchar_t * path, ma_uint32 mode, ma_vfs_file * file) {
    ma_vfs_open_w(inner_vfs(vfs), path, mode, file);
}

static ma_result vfs_close(ma_vfs * vfs, ma_vfs_file file) {
    return ma_vfs_close(inner_vfs(vfs), file);
}

static ma_result vfs_read(ma_vfs * vfs, ma_vfs_file file, void * dst, size_t size, size_t * bytes_read) {
    return ma_vfs_read(inner_vfs(vfs), file, dst, size, bytes_read);
}

static ma_result vfs_write(ma_vfs * vfs, ma_vfs_file file, const void * src, size_t size, size_t * bytes_written) {
    return ma_vfs_write(inner_vfs(vfs), file, src, size, bytes_written);
}

static ma_result vfs_seek(ma_vfs * vfs, ma_vfs_file file, ma_int64 offset, ma_seek_origin orgin) {
    return ma_vfs_seek(inner_vfs(vfs), file, offset, origin);
}

static ma_result vfs_tell(ma_vfs * vfs, ma_vfs_file file, ma_int64 * cursor) {
    return ma_vfs_tell(inner_vfs(vfs), file, cursor);
}

static ma_result vfs_info(ma_vfs * vfs, ma_vfs_file file, ma_file_info * info) {
    return ma_vfs_info(inner_vfs(vfs), file, info);
}

static ma_result vfs_init(utf8_vfs * vfs) {
    vfs->cb.onOpen = vfs_open;
    vfs->cb.onOpenW = vfs_open_w;
    vfs->cb.onClose = vfs_close;
    vfs->cb.onRead = vfs_read;
    vfs->cb.onWrite = vfs_write;
    vfs->cb.onSeek = vfs_seek;
    vfs->cb.onTell = vfs_tell;
    vfs->cb.onInfo = vfs_info;
    return ma_default_vfs_init(&vfs->inner, NULL);
}
#endif

const char * result_to_string(result result) {
    switch (result) {
    case RESULT_SUCCESS:
        return "Success";
    case RESULT_ERROR:
        return "Unknown error";
    case RESULT_INVALID_ARGS:
        return "Invalid argument";
    case RESULT_INVALID_OPERATION:
        return "Invalid operation";
    case RESULT_OUT_OF_MEMORY:
        return "Out of memory";
    case RESULT_FILE_NOT_FOUND:
        return "File not found";
    case RESULT_INVALID_FILE:
        return "Invalid or unsupported file";
    case RESULT_NO_BACKEND:
        return "No audio backend available";
    case RESULT_DEVICE_ERROR:
        return "Audio device error";
    default:
        return "Unknown result";
    }
}

result _result(ma_result result)
{
    switch (result) {
    case MA_SUCCESS:
        return RESULT_SUCCESS;
    case MA_INVALID_ARGS:
        return RESULT_INVALID_ARGS;
    case MA_INVALID_OPERATION:
        return RESULT_INVALID_OPERATION;
    case MA_OUT_OF_MEMORY:
        return RESULT_OUT_OF_MEMORY;
    case MA_DOES_NOT_EXIST:
        return RESULT_FILE_NOT_FOUND;
    case MA_INVALID_FILE:
    case MA_INVALID_DATA:
    case MA_FORMAT_NOT_SUPPORTED:
    case MA_NOT_IMPLEMENTED:
        return RESULT_INVALID_FILE;
    case MA_NO_BACKEND:
        return RESULT_NO_BACKEND;
    case MA_NO_DEVICE:
    case MA_DEVICE_NOT_INITIALIZED:
    case MA_FAILED_TO_INIT_BACKEND:
    case MA_FAILED_TO_OPEN_BACKEND_DEVICE:
    case MA_FAILED_TO_START_BACKEND_DEVICE:
        return RESULT_DEVICE_ERROR;
    default:
        return RESULT_ERROR;
    }
}

static void default_log(void * user_data, log_level level, const char * message) {
    (void)user_data;
    if (level == LOG_LEVEL_ERROR) {
        fprintf(stderr, "[Error]: %s\n", message);
    } else if (level == LOG_LEVEL_WARNING) {
        fprintf(stderr, "[Warning]: %s\n", message);
    }
}

static log_proc g_log_proc = default_log;
static void * g_log_user_data = NULL;

void set_log_callback(log_proc callback, void * user_data) {
    g_log_proc = callback;
    g_log_user_data = user_data;
}

#define HAS_FIELD(config, type, field) \
    ( (config)->struct_size >= offsetof(type, field) + sizeof( ( (type *)0 )->field) )

static ma_result ma_decoding_backend_init__libvorbis(void * pUserData, ma_read_proc onRead, ma_seek_proc onSeek, ma_tell_proc onTell, void * pReadSeekTellUserData, const ma_decoding_backend_config * pConfig, const ma_allocation_callbacks * pAllocationCallbacks, ma_data_source ** ppBackend) {
    ma_result result;
    ma_libvorbis * pVorbis;
    (void)pUserData;
    pVorbis = (ma_libvorbis *)ma_malloc(sizeof(*pVorbis), pAllocationCallbacks);
    if(pVorbis == NULL) {
        return MA_OUT_OF_MEMORY;
    }

    result = ma_libvorbis_init(onRead, onSeek, onTell, pReadSeekTellUserData, pConfig, pAllocationCallbacks, pVorbis);
    if(result != MA_SUCCESS) {
        ma_free(pVorbis, pAllocationCallbacks);
        return result;
    }

    *ppBackend = pVorbis;
    return MA_SUCCESS;
}

static ma_result ma_decoding_backend_init_file__libvorbis(void * pUserData, const char * pFilePath, const ma_decoding_backend_config * pConfig, const ma_allocation_callbacks * pAllocationCallbacks, ma_data_source ** ppBackend) {
    ma_result result;
    ma_libvorbis * pVorbis;
    (void)pUserData;
    pVorbis = (ma_libvorbis *)ma_malloc(sizeof(*pVorbis), pAllocationCallbacks);
    if(pVorbis == NULL) {
        return MA_OUT_OF_MEMORY;
    }

    result = ma_libvorbis_init_file(pFilePath, pConfig, pAllocationCallbacks, pVorbis);
    if(result != MA_SUCCESS) {
        ma_free(pVorbis, pAllocationCallbacks);
        return result;
    }

    *ppBackend = pVorbis;
    return MA_SUCCESS;
}

static void ma_decoding_backend_uninit__libvorbis(void * pUserData, ma_data_source * pBackend, const ma_allocation_callbacks * pAllocationCallbacks) {
    ma_libvorbis * pVorbis = (ma_libvorbis *)pBackend;
    (void)pUserData;
    ma_libvorbis_uninit(pVorbis, pAllocationCallbacks);
    ma_free(pVorbis, pAllocationCallbacks);
}

static ma_decoding_backend_vtable g_ma_decoding_backend_vtable_libvorbis = {
    ma_decoding_backend_init__libvorbis,
    ma_decoding_backend_init_file__libvorbis,
    NULL,
    NULL,
    ma_decoding_backend_uninit__libvorbis
};

result device_create(const device_config * config, audio_device ** out_device) {
    device_config defaults = device_config_init();
    ma_engine_config engine_config;
    audio_device * device;
    ma_result result;
    uint32_t listener_count = 0;
    uint32_t sample_rate = 0;
    uint32_t channels = 0;
    if (!out_device) {
        return RESULT_INVALID_ARGS;
    }

    *out_device = NULL;
    if(!config) {
        config = &defaults;
    }

    if (config->struct_size == 0) {
        return RESULT_INVALID_ARGS;
    }

    if (HAS_FIELD(config, device_config, listener_count)) {
        listener_count = config->listener_count;
    }

    if (HAS_FIELD(config, device_config, sample_rate)) {
        sample_rate = config->sample_rate;
    }

    if (HAS_FIELD(config, device_config, channels)) {
        channels = config->channels;
    }

    if (listener_count == 0) {
        listener_count = MAX_LISTENERS;
    }

    if (listener_count > MAX_LISTENERS || listener_count > MA_ENGINE_MAX_LISTENERS) {
        return RESULT_INVALID_ARGS;
    }

    device = calloc(1, sizeof(audio_device));
    if (!device) {
        return RESULT_OUT_OF_MEMORY;
    }

    ma_decoding_backend_vtable * custom_backend_vtable[] = { &g_ma_decoding_backend_vtable_libvorbis };
    ma_resource_manager_config resource_manager_config = ma_resource_manager_config_init();
    resource_manager_config.ppCustomDecodingBackendVTables = custom_backend_vtable;
    resource_manager_config.customDecodingBackendCount = sizeof(custom_backend_vtable) / sizeof(custom_backend_vtable[0]);
    resource_manager_config.pCustomDecodingBackendUserData = NULL;
    ma_resource_manager_init(&resource_manager_config, &device->resource_manager);
    engine_config = ma_engine_config_init();
    engine_config.listenerCount = listener_count;
    engine_config.sampleRate = sample_rate;
    engine_config.channels = channels;
    engine_config.pResourceManager = &device->resource_manager;
#if defined(_WIN32)
    result = vfs_init(&device->vfs);
    if (result != MA_SUCCESS) {
        free(device);
        return _result(result);
    }

    engine_config.pResourceManagerVFS = &device->vfs;
#endif
    result = ma_engine_init(&engine_config, &device->engine);
    if (result != MA_SUCCESS) {
        free(device);
        return _result(result);
    }

    device->ref_count = 1;
    device->listener_count = listener_count;
    *out_device = device;
    return RESULT_SUCCESS;
}

static void retain_device(audio_device * device) {
    ma_spinlock_lock(&device->lock);
    device->ref_count++;
    ma_spinlock_unlock(&device->lock);
}

void release_device(audio_device * device) {
    uint32_t ref_count;
    if (!device) {
        return;
    }

    ma_spinlock_lock(&device->lock);
    ref_count = device->ref_count--;
    ma_spinlock_unlock(&device->lock);
    if (ref_count == 0) {
        free_one_shots(device, NULL, 1);
        ma_engine_uninit(&device->engine);
        ma_resource_manager_uninit(&device->resource_manager)
        free(device);
    }
}

void device_destroy(audio_device * device) {
    release_device(device);
}

static volatile ma_spinlock g_default_lock = 0;
static audio_device * g_default_device = NULL;
static int g_default_failed = 0;

audio_device * acquire_device(audio_device * device) {
    if (device) {
        retain_device(device);
        return device;
    }

    ma_spinlock_lock(&g_default_lock);
    if (!g_default_device && !g_default_failed) {
        if (device_create(NULL, &g_default_device) != RESULT_SUCCESS) {
            g_default_failed = 1;
        }
    }

    device = g_default_device;
    if (device) {
        retain_device(device);
    }

    ma_spinlock_unlock(&g_default_lock);
    return device;
}

void device_shutdown() {
    audio_device * device;
    ma_spinlock_lock(&g_default_lock);
    device = g_default_device;
    g_default_device = NULL;
    g_default_failed = 0;
    ma_spinlock_unlock(&g_default_lock);
    release_device(device);
}

void device_set_master_volume(audio_device * device, float volume) {
    device = acquire_device(device);
    if (!device) {
        return;
    }

    ma_engine_set_volume(&device->engine, volume);
    release_device(device);
}

float device_get_master_volume(audio_device * device) {
    device = acquire_device(device);
    if (!device) {
        return 0.0f;
    }

    float volume = ma_engine_get_volume(&device->engine);
    release_device(device);
    return volume;
}

uint32_t device_get_sample_rate(audio_device * device) {
    device = acquire_device(device);
    if (!device) {
        return 0;
    }

    uint32_t sample_rate = ma_engine_get_sample_rate(&device->engine);
    release_device(device);
    return sample_rate;
}

uint32_t device_get_channels(audio_device * device) {
    device = acquire_device(device);
    if (!device) {
        return 0;
    }

    uint32_t channels = ma_engine_get_channels(&device->engine);
    release_device(device);
    return channels;
}

uint32_t device_get_listener_count(audio_device * device) {
    device = acquire_device(device);
    if (!device) {
        return 0;
    }

    uint32_t listener_count = device->listener_count;
    release_device(device);
    return listener_count;
}

int device_is_running(audio_device * device) {
    ma_device * ma_dev = ma_engine_get_device(&device->engine);
    if (!ma_dev || ma_device_get_state(ma_dev) != ma_device_state_started) {
        return 0;
    }

    return 1;
}

result device_play_sound(audio_device * device, const char * path) {
    if (!path) {
        return RESULT_INVALID_ARGS;
    }

    device = acquire_device(device);
    if (!device) {
        return RESULT_DEVICE_ERROR;
    }

    ma_result result = ma_engine_play_sound(&device->engine, path, NULL);
    release_device(device);
    return _result(result);
}

result group_play_sound(audio_group * group, const char * path) {
    if (!group) {
        return device_play_sound(NULL, path);
    }

    if (!path) {
        return RESULT_INVALID_ARGS;
    }

    ma_result result = ma_engine_play_sound(&group->device->engine, path, &group->group);
    return _result(result);
}

static const vec3 zero = { 0.0f, 0.0f, 0.0f };

static vec3 vec3_new(ma_vec3f v) {
    vec3 result;
    result.x = v.x;
    result.y = v.y;
    result.z = v.z;
    return result;
}

static audio_device * acquire_listener(audio_device * device, uint32_t index) {
    device = acquire_device(device);
    if (device && index >= device->listener_count) {
        release_device(device);
        return NULL;
    }

    return device;
}

void device_listener_set_position(audio_device * device, uint32_t index, vec3 position) {
    device = acquire_listener(device, index);
    if (!device) {
        return;
    }

    ma_engine_listener_set_position(&device->engine, index, position.x, position.y, position.z);
    release_device(device);
}

vec3 device_listener_get_position(audio_device * device, uint32_t index) {
    device = acquire_listener(device, index);
    if (!device) {
        return zero;
    }

    vec3 position = vec3_new(ma_engine_listener_get_position(&device->engine, index));
    release_device(device);
    return position;
}

void device_listener_set_direction(audio_device * device, uint32_t index, vec3 direction) {
    device = acquire_listener(device, index);
    if (!device) {
        return;
    }

    ma_engine_listener_set_direction(&device->engine, index, direction.x, direction.y, direction.z);
    release_device(device);
}

vec3 device_listener_get_direction(audio_device * device, uint32_t index) {
    device = acquire_listener(device, index);
    if (!device) {
        return zero;
    }

    vec3 direction = vec3_new(ma_engine_listener_get_direction(&device->engine, index));
    release_device(device);
    return direction;
}

void device_listener_set_world_up(audio_device * device, uint32_t index, vec3 up) {
    device = acquire_listener(device, index);
    if (!device) {
        return;
    }

    ma_engine_listener_set_world_up(&device->engine, index, up.x, up.y, up.z);
    release_device(device);
}

vec3 device_listener_get_world_up(audio_device * device, uint32_t index) {
    device = acquire_listener(device, index);
    if (!device) {
        return zero;
    }

    vec3 up = vec3_new(ma_engine_listener_get_world_up(&device->engine, index));
    release_device(device);
    return up;
}

void device_listener_set_cone(audio_device * device, uint32_t index, float inner_angle, float outer_angle, float outer_gain) {
    device = acquire_listener(device, index);
    if (!device) {
        return;
    }

    ma_engine_listener_set_cone(&device->engine, index, inner_angle, outer_angle, outer_gain);
    release_device(device);
}

void device_listener_get_cone(audio_device * device, uint32_t index, float * inner_angle, float * outer_angle, float * outer_gain) {
    float inner = 0.0f, outer = 0.0f, gain = 0.0f;
    device = acquire_listener(device, index);
    if (device) {
        ma_engine_listener_get_cone(&device->engine, index, &inner, &outer, &gain);
        release_device(device);
    }

    if (inner_angle) *inner_angle = inner;
    if (outer_angle) *outer_angle = outer;
    if (outer_gain) *outer_gain = gain;
}

ma_result my_ma_sound_play(ma_sound * sound, fade_out * fade_out) {
    const ma_uint64 now = ma_engine_get_time_in_pcm_frames(ma_sound_get_engine(sound));
    if (fade_out->active) {
        ma_sound_reset_stop_time(sound);
        ma_sound_set_fade_in_pcm_frames(sound, fade_out->volume, fade_out->volume, 0);
        fade_out->active = 0;
    } else if (ma_node_get_state_time(sound, ma_node_state_stopped) <= now) {
        ma_sound_reset_stop_time(sound);
    }

    return ma_sound_start(sound);
}

ma_result my_ma_sound_stop_with_fade(ma_sound * sound, fade_out * fade_out, uint64_t milliseconds) {
    if (milliseconds == 0 || !ma_sound_is_playing(sound)) {
        return ma_sound_stop(sound);
    }

    if (!fade_out->active) {
        fade_out->volume = ma_sound_get_current_fade_volume(sound);
        fade_out->active = 1;
    }

    return ma_sound_stop_with_fade_in_milliseconds(sound, milliseconds);
}

void free_finished_one_shots(audio_device * device) {
    one_shot ** link = &device->one_shots;
    while (*link) {
        if (ma_sound_at_end(&(*link)->sound)) {
            free_one_shot(device, link);
        } else {
            link = &(*link)->next;
        }
    }
}

int group_is_playing(audio_group * group) {
    for (; group; group = group->parent) {
        if (!ma_sound_is_playing(&group->group)) {
            return 0;
        }
    }

    return 1;
}

void free_oldest_one_shot(audio_device * device) {
    one_shot ** link = &device->one_shots;
    if (!*link) {
        return;
    }

    while ((*link)->next) {
        link = &(*link)->next;
    }

    free_one_shot(device, link);
}

ma_node * group_node(audio_device * device, audio_group * group) {
    return group ? (ma_node *)&group->group : (ma_node *)ma_engine_get_endpoint(&device->engine);
}

void retain_group(audio_group * group) {
    if (group) {
        group->ref_count++;
    }
}

void release_group(audio_group * group) {
    if (!group || group->ref_count-- > 0) {
        return;
    }

    free_one_shots(group->device, group, 0);
    ma_sound_group_uninit(&group->group);
    release_group(group->parent);
    release_device(group->device);
    free(group);
}

result group_create(audio_device * device, audio_group * parent, audio_group ** out_group) {
    if (!out_group) {
        return RESULT_INVALID_ARGS;
    }

    *out_group = NULL;
    if (parent && device && parent->device != device) {
        return RESULT_INVALID_ARGS;
    }

    audio_group * group = calloc(1, sizeof(audio_group));
    if (!group) {
        return RESULT_OUT_OF_MEMORY;
    }

    group->device = acquire_device(parent ? parent->device : device);
    if (!group->device) {
        free(group);
        return RESULT_DEVICE_ERROR;
    }

    ma_result result = ma_sound_group_init(&group->device->engine, 0, parent ? &parent->group : NULL, &group->group);
    if (result != MA_SUCCESS) {
        release_device(device);
        free(group);
        return _result(result);
    }

    retain_group(parent);
    group->parent = parent;
    group->ref_count = 1;
    *out_group = group;
    return RESULT_SUCCESS;
}

void group_destroy(audio_group * group) {
    release_group(group);
}

void group_retain(audio_group * group) {
    retain_group(group);
}

result move_to_group(audio_device * device, ma_node * node, audio_group ** current, audio_group * group, const char * function) {
    if (group && group->device != device) {
        return RESULT_INVALID_ARGS;
    }

    if (group == *current) {
        return RESULT_SUCCESS;
    }

    ma_result result = ma_node_attach_output_bus(node, 0, group_node(device, group), 0);
    if (result != MA_SUCCESS) {
        return _result(result);
    }

    retain_group(group);
    release_group(*current);
    *current = group;
    return RESULT_SUCCESS;
}

result group_play(audio_group * group) {
    if (!group) {
        return RESULT_INVALID_ARGS;
    }

    return _result(my_ma_sound_play(&group->group, &group->fade_out));
}

result group_stop(audio_group * group) {
    if (!group) {
        return RESULT_INVALID_ARGS;
    }

    return _result(ma_sound_group_stop(&group->group));
}

result group_stop_with_fade(audio_group * group, uint64_t milliseconds) {
    if (!group) {
        return RESULT_INVALID_ARGS;
    }

    return _result(my_ma_sound_stop_with_fade(&group->group, &group->fade_out, milliseconds));
}

void group_set_volume(audio_group * group, float volume) {
    if (group) {
        ma_sound_group_set_volume(&group->group, volume);
    }
}

float group_get_volume(audio_group * group) {
    return group ? ma_sound_group_get_volume(&group->group) : 0.0f;
}

void group_set_pan(audio_group * group, float pan) {
    if (group) {
        ma_sound_group_set_pan(&group->group, pan);
    }
}

float group_get_pan(audio_group * group) {
    return group ? ma_sound_group_get_pan(&group->group) : 0.0f;
}

void group_set_pitch(audio_group * group, float pitch) {
    if (group && pitch > 0.0f) {
        ma_sound_group_set_pitch(&group->group, pitch);
    }
}

float group_get_pitch(audio_group * group) {
    return group ? ma_sound_group_get_pitch(&group->group) : 0.0f;
}

void group_set_fade(audio_group * group, float begin_volume, float end_volume, uint64_t milliseconds) {
    if (group) {
        ma_sound_group_set_fade_in_milliseconds(&group->group, begin_volume < 0.0f ? -1.0f : begin_volume, end_volume, milliseconds);
    }
}

#define KNOWN_SOUND_FLAGS \
    (SOUND_FLAG_STREAM | SOUND_FLAG_NO_SPATIALIZATION | SOUND_FLAG_LOOPING)

static result my_sound_create(audio_device * device, audio_group * group, const char * path, sound_flags flags, audio_sound ** out_sound) {
    ma_uint32 ma_flags = 0;
    if (!out_sound) {
        return RESULT_INVALID_ARGS;
    }

    *out_sound = NULL;
    if (!path) {
        return RESULT_INVALID_ARGS;
    }

    if (flags & ~KNOWN_SOUND_FLAGS) {
        return RESULT_INVALID_ARGS;
    }

    ma_flags |= (flags & SOUND_FLAG_STREAM) ? MA_SOUND_FLAG_STREAM : MA_SOUND_FLAG_DECODE;
    if (flags & SOUND_FLAG_NO_SPATIALIZATION) {
        ma_flags |= MA_SOUND_FLAG_NO_SPATIALIZATION;
    }

    if (flags & SOUND_FLAG_LOOPING) {
        ma_flags |= MA_SOUND_FLAG_LOOPING;
    }

    audio_sound * sound = calloc(1, sizeof(audio_sound));
    if (!sound) {
        return RESULT_OUT_OF_MEMORY;
    }

    sound->device = acquire_device(group ? group->device : device);
    if (!sound->device) {
        free(sound);
        return RESULT_DEVICE_ERROR;
    }

    ma_result result = ma_sound_init_from_file(&sound->device->engine, path, ma_flags, group ? &group->group : NULL, NULL, &sound->sound);
    if (result != MA_SUCCESS) {
        release_device(sound->device);
        free(sound);
        return _result(result);
    }

    retain_group(group);
    sound->group = group;
    *out_sound = sound;
    return RESULT_SUCCESS;
}

result sound_create(audio_device * device, const char * path, sound_flags flags, audio_sound ** out_sound) {
    return my_sound_create(device, NULL, path, flags, out_sound);
}

result sound_create_in_group(audio_group * group, const char * path, sound_flags flags, audio_sound ** out_sound) {
    return my_sound_create(NULL, group, path, flags, out_sound);
}

void sound_destroy(audio_sound * sound) {
    if (!sound) {
        return;
    }

    ma_sound_uninit(&sound->sound);
    release_group(sound->group);
    release_device(sound->device);
    free(sound);
}

result sound_play(audio_sound * sound) {
    if (!sound) {
        return RESULT_INVALID_ARGS;
    }

    return _result(my_ma_sound_play(&sound->sound, &sound->fade_out));
}

result sound_stop(audio_sound * sound) {
    if (!sound) {
        return RESULT_INVALID_ARGS;
    }

    return _result(ma_sound_stop(&sound->sound));
}

result sound_stop_with_fade(audio_sound * sound, uint64_t milliseconds) {
    if (!sound) {
        return RESULT_INVALID_ARGS;
    }

    return _result(my_ma_sound_stop_with_fade(&sound->sound, &sound->fade_out, milliseconds));
}

result sound_set_group(audio_sound * sound, audio_group * group) {
    if (!sound) {
        return RESULT_INVALID_ARGS;
    }

    return move_to_group(sound->device, &sound->sound, &sound->group, group, "sound_set_group");
}

audio_group * sound_get_group(audio_sound * sound) {
    return sound ? sound->group : NULL;
}

result sound_play_one_shot(audio_sound * sound) {
    ma_uint32 flags = 0;
    float inner, outer, gain;
    if (!sound) {
        return RESULT_INVALID_ARGS;
    }

    ma_sound * source = &sound->sound;
    if (!source->pResourceManagerDataSource || (source->pResourceManagerDataSource->flags & MA_RESOURCE_MANAGER_DATA_SOURCE_FLAG_STREAM)) {
        return RESULT_INVALID_OPERATION;
    }

    if (!device_is_running(sound->device) || !group_is_playing(sound->group)) {
        return RESULT_SUCCESS;
    }

    free_finished_one_shots(sound->device);
    if (sound->device->one_shot_count >= 64) {
        free_oldest_one_shot(sound->device);
    }

    one_shot * shot = calloc(1, sizeof(one_shot));
    if (!shot) {
        return RESULT_OUT_OF_MEMORY;
    }

    if (!ma_sound_is_spatialization_enabled(source)) {
        flags |= MA_SOUND_FLAG_NO_SPATIALIZATION;
    }

    ma_sound * copy = &shot->sound;
    ma_result result = ma_sound_init_copy(&sound->device->engine, source, flags, sound->group ? &sound->group->group : NULL, copy);
    if (result != MA_SUCCESS) {
        free(shot);
        return result == MA_INVALID_OPERATION ? RESULT_INVALID_OPERATION : _result(result);
    }

    ma_sound_set_volume(copy, ma_sound_get_volume(source) * ma_sound_get_current_fade_volume(source));
    ma_sound_set_pan(copy, ma_sound_get_pan(source));
    ma_sound_set_pitch(copy, ma_sound_get_pitch(source));
    ma_sound_set_position(copy, ma_sound_get_position(source).x, ma_sound_get_position(source).y, ma_sound_get_position(source).z);
    ma_sound_set_direction(copy, ma_sound_get_direction(source).x, ma_sound_get_direction(source).y, ma_sound_get_direction(source).z);
    ma_sound_set_velocity(copy, ma_sound_get_velocity(source).x, ma_sound_get_velocity(source).y, ma_sound_get_velocity(source).z);
    ma_sound_get_cone(source, &inner, &outer, &gain);
    ma_sound_set_cone(copy, inner, outer, gain);
    ma_sound_set_attenuation_model(copy, ma_sound_get_attenuation_model(source));
    ma_sound_set_rolloff(copy, ma_sound_get_rolloff(source));
    ma_sound_set_min_gain(copy, ma_sound_get_min_gain(source));
    ma_sound_set_max_gain(copy, ma_sound_get_max_gain(source));
    ma_sound_set_min_distance(copy, ma_sound_get_min_distance(source));
    ma_sound_set_max_distance(copy, ma_sound_get_max_distance(source));
    ma_sound_set_doppler_factor(copy, ma_sound_get_doppler_factor(source));
    ma_uint32 listener = ma_sound_get_pinned_listener_index(source);
    if (listener != MA_LISTENER_INDEX_CLOSEST) {
        ma_sound_set_pinned_listener_index(copy, listener);
    }

    result = ma_sound_start(copy);
    if (result != MA_SUCCESS) {
        ma_sound_uninit(copy);
        free(shot);
        return _result(result);
    }

    shot->group = sound->group;
    shot->next = sound->device->one_shots;
    sound->device->one_shots = shot;
    sound->device->one_shot_count++;
    return RESULT_SUCCESS;
}

result sound_seek(audio_sound * sound, uint64_t milliseconds) {
    ma_uint32 sample_rate = 0;
    if (!sound) {
        return RESULT_INVALID_ARGS;
    }

    ma_result result = ma_sound_get_data_format(&sound->sound, NULL, NULL, &sample_rate, NULL, 0);
    if (result != MA_SUCCESS) {
        return _result(result);
    }

    return _result(ma_sound_seek_to_pcm_frame(&sound->sound, ((ma_uint64)sample_rate * milliseconds) / 1000));
}

float sound_get_duration_seconds(audio_sound * sound) {
    float length = 0.0f;
    if (sound) {
        ma_sound_get_length_in_seconds(&sound->sound, &length);
    }

    return length;
}

float sound_get_cursor_seconds(audio_sound * sound) {
    float cursor = 0.0f;
    if (sound) {
        ma_sound_get_cursor_in_seconds(&sound->sound, &cursor);
    }

    return cursor;
}

int sound_is_playing(audio_sound * sound) {
    return (sound && ma_sound_is_playing(&sound->sound)) ? 1 : 0;
}

int sound_is_at_end(audio_sound * sound) {
    return (sound && ma_sound_at_end(&sound->sound)) ? 1 : 0;
}

void sound_set_looping(audio_sound * sound, int looping) {
    if (sound) {
        ma_sound_set_looping(&sound->sound, looping ? MA_TRUE : MA_FALSE);
    }
}

int sound_is_looping(audio_sound * sound) {
    return (sound && ma_sound_is_looping(&sound->sound)) ? 1 : 0;
}

void sound_set_volume(audio_sound * sound, float volume) {
    if (sound) {
        ma_sound_set_volume(&sound->sound, volume);
    }
}

float sound_get_volume(audio_sound * sound) {
    return sound ? ma_sound_get_volume(&sound->sound) : 0.0f;
}

void sound_set_pan(audio_sound * sound, float pan) {
    if (sound) {
        ma_sound_set_pan(&sound->sound, pan);
    }
}

float sound_get_pan(audio_sound * sound) {
    return sound ? ma_sound_get_pan(&sound->sound) : 0.0f;
}

void sound_set_pitch(audio_sound * sound, float pitch) {
    if (sound && pitch > 0.0f) {
        ma_sound_set_pitch(&sound->sound, pitch);
    }
}

float sound_get_pitch(audio_sound * sound) {
    return sound ? ma_sound_get_pitch(&sound->sound) : 0.0f;
}

void sound_set_fade(audio_sound * sound, float begin_volume, float end_volume, uint64_t milliseconds) {
    if (sound) {
        ma_sound_set_fade_in_milliseconds(&sound->sound, begin_volume < 0.0f ? -1.0f : begin_volume, end_volume, milliseconds);
    }
}

void sound_schedule_start(audio_sound * sound, uint64_t milliseconds) {
    if (sound) {
        const ma_uint64 now = ma_engine_get_time_in_milliseconds(&sound->device->engine);
        ma_sound_set_start_time_in_milliseconds(&sound->sound, now + milliseconds);
    }
}

void sound_schedule_stop(audio_sound * sound, uint64_t milliseconds) {
    if (sound) {
        const ma_uint64 now = ma_engine_get_time_in_milliseconds(&sound->device->engine);
        ma_sound_set_stop_time_in_milliseconds(&sound->sound, now + milliseconds);
    }
}

void sound_set_pinned_listener(audio_sound * sound, uint32_t listener) {
    if (!sound) {
        return;
    }

    if (listener == LISTENER_CLOSEST) {
        sound_unpin_listener(&sound->sound);
    } else if (listener < sound->device->listener_count) {
        ma_sound_set_pinned_listener_index(&sound->sound, listener);
    }
}

uint32_t sound_get_pinned_listener(audio_sound * sound) {
    if (!sound) {
        return LISTENER_CLOSEST;
    }

    ma_uint32 index = ma_sound_get_pinned_listener_index(&sound->sound);
    return index == MA_LISTENER_INDEX_CLOSEST ? LISTENER_CLOSEST : index;
}

void sound_set_position(audio_sound * sound, vec3 position) {
    if (sound) {
        ma_sound_set_position(&sound->sound, position.x, position.y, position.z);
    }
}

vec3 sound_get_position(audio_sound * sound) {
    return sound ? vec3_new(ma_sound_get_position(&sound->sound)) : zero;
}

void sound_set_direction(audio_sound * sound, vec3 direction) {
    if (sound) {
        ma_sound_set_direction(&sound->sound, direction.x, direction.y, direction.z);
    }
}

vec3 sound_get_direction(audio_sound * sound) {
    return sound ? vec3_new(ma_sound_get_direction(&sound->sound)) : zero;
}

void sound_set_velocity(audio_sound * sound, vec3 velocity) {
    if (sound) {
        ma_sound_set_velocity(&sound->sound, velocity.x, velocity.y, velocity.z);
    }
}

vec3 sound_get_velocity(audio_sound * sound) {
    return sound ? vec3_new(ma_sound_get_velocity(&sound->sound)) : zero;
}

void sound_set_cone(audio_sound * sound, float inner_angle, float outer_angle, float outer_gain) {
    if (sound) {
        ma_sound_set_cone(&sound->sound, inner_angle, outer_angle, outer_gain);
    }
}

void sound_get_cone(audio_sound * sound, float * inner_angle, float * outer_angle, float * outer_gain) {
    ma_sound_get_cone(sound ? &sound->sound : NULL, inner_angle, outer_angle, outer_gain);
}

void sound_set_attenuation_model(audio_sound * sound, attenuation_model model) {
    if (!sound) {
        return;
    }

    switch (model) {
    case ATTENUATION_MODEL_NONE:
        ma_sound_set_attenuation_model(&sound->sound, ma_attenuation_model_none);
        break;
    case ATTENUATION_MODEL_INVERSE:
        ma_sound_set_attenuation_model(&sound->sound, ma_attenuation_model_inverse);
        break;
    case ATTENUATION_MODEL_LINEAR:
        ma_sound_set_attenuation_model(&sound->sound, ma_attenuation_model_linear);
        break;
    case ATTENUATION_MODEL_EXPONENTIAL:
        ma_sound_set_attenuation_model(&sound->sound, ma_attenuation_model_exponential);
        break;
    default:
        break;
    }
}

attenuation_model sound_get_attenuation_model(audio_sound * sound) {
    if (!sound) {
        return ATTENUATION_MODEL_NONE;
    }

    switch (ma_sound_get_attenuation_model(&sound->sound)) {
    case ma_attenuation_model_inverse:
        return ATTENUATION_MODEL_INVERSE;
    case ma_attenuation_model_linear:
        return ATTENUATION_MODEL_LINEAR;
    case ma_attenuation_model_exponential:
        return ATTENUATION_MODEL_EXPONENTIAL;
    case ma_attenuation_model_none:
    default:
        return ATTENUATION_MODEL_NONE;
    }
}

void sound_set_rolloff(audio_sound * sound, float rolloff) {
    if (sound) {
        ma_sound_set_rolloff(&sound->sound, rolloff);
    }
}

float sound_get_rolloff(audio_sound * sound) {
    return sound ? ma_sound_get_rolloff(&sound->sound) : 0.0f;
}

void sound_set_min_gain(audio_sound * sound, float min_gain) {
    if (sound) {
        ma_sound_set_min_gain(&sound->sound, min_gain);
    }
}

float sound_get_min_gain(audio_sound * sound) {
    return sound ? ma_sound_get_min_gain(&sound->sound) : 0.0f;
}

void sound_set_max_gain(audio_sound * sound, float max_gain) {
    if (sound) {
        ma_sound_set_max_gain(&sound->sound, max_gain);
    }
}

float sound_get_max_gain(audio_sound * sound) {
    return sound ? ma_sound_get_max_gain(&sound->sound) : 0.0f;
}

void sound_set_min_distance(audio_sound * sound, float min_distance) {
    if (sound) {
        ma_sound_set_min_distance(&sound->sound, min_distance);
    }
}

float sound_get_min_distance(audio_sound * sound) {
    return sound ? ma_sound_get_min_distance(&sound->sound) : 0.0f;
}

void sound_set_max_distance(audio_sound * sound, float max_distance) {
    if (sound) {
        ma_sound_set_max_distance(&sound->sound, max_distance);
    }
}

float sound_get_max_distance(audio_sound * sound) {
    return sound ? ma_sound_get_max_distance(&sound->sound) : 0.0f;
}

void sound_set_doppler_factor(audio_sound * sound, float doppler_factor) {
    if (sound) {
        ma_sound_set_doppler_factor(&sound->sound, doppler_factor);
    }
}

float sound_get_doppler_factor(audio_sound * sound) {
    return sound ? ma_sound_get_doppler_factor(&sound->sound) : 0.0f;
}

static int to_ma_waveform_type(waveform_type type, ma_waveform_type * out_type) {
    switch (type) {
    case WAVEFORM_TYPE_SINE:
        *out_type = ma_waveform_type_sine;
        return 1;
    case WAVEFORM_TYPE_SQUARE:
        *out_type = ma_waveform_type_square;
        return 1;
    case WAVEFORM_TYPE_TRIANGLE:
        *out_type = ma_waveform_type_triangle;
        return 1;
    case WAVEFORM_TYPE_SAWTOOTH:
        *out_type = ma_waveform_type_sawtooth;
        return 1;
    default:
        return 0;
    }
}

static result my_waveform_create(audio_device * device, audio_group * group, waveform_type type, float amplitude, float frequency, audio_waveform ** out_waveform) {
    ma_waveform_type ma_type;
    if (!out_waveform) {
        return RESULT_INVALID_ARGS;
    }

    *out_waveform = NULL;
    if (!to_ma_waveform_type(type, &ma_type)) {
        return RESULT_INVALID_ARGS;
    }

    audio_waveform * waveform = calloc(1, sizeof(audio_waveform));
    if (!waveform) {
        return RESULT_OUT_OF_MEMORY;
    }

    waveform->device = acquire_device(group ? group->device : device);
    if (!waveform->device) {
        free(waveform);
        return RESULT_DEVICE_ERROR;
    }

    ma_engine * engine = &waveform->device->engine;
    waveform->type = type;
    waveform->amplitude = amplitude;
    waveform->frequency = frequency;
    ma_waveform_config waveform_config = ma_waveform_config_init(ma_format_f32, ma_engine_get_channels(engine), ma_engine_get_sample_rate(engine), ma_type, (double)amplitude, (double)frequency);
    ma_result result = ma_waveform_init(&waveform_config, &waveform->waveform);
    if (result != MA_SUCCESS) {
        release_device(waveform->device);
        free(waveform);
        return _result(result);
    }

    ma_data_source_node_config node_config = ma_data_source_node_config_init(&waveform->waveform);
    result = ma_data_source_node_init(ma_engine_get_node_graph(engine), &node_config, NULL, &waveform->node);
    if (result != MA_SUCCESS) {
        ma_waveform_uninit(&waveform->waveform);
        release_device(waveform->device);
        free(waveform);
        return _result(result);
    }

    result = ma_node_set_state(&waveform->node, ma_node_state_stopped);
    if (result == MA_SUCCESS) {
        result = ma_node_attach_output_bus(&waveform->node, 0, group_node(waveform->device, group), 0);
    }

    if (result != MA_SUCCESS) {
        ma_data_source_node_uninit(&waveform->node, NULL);
        ma_waveform_uninit(&waveform->waveform);
        release_device(waveform->device);
        free(waveform);
        return _result(result);
    }

    retain_group(group);
    waveform->group = group;
    *out_waveform = waveform;
    return RESULT_SUCCESS;
}

result waveform_create(audio_device * device, waveform_type type, float amplitude, float frequency, audio_waveform ** out_waveform) {
    return my_waveform_create(device, NULL, type, amplitude, frequency, out_waveform);
}

result waveform_create_in_group(audio_group * group, waveform_type type, float amplitude, float frequency, audio_waveform ** out_waveform) {
    return my_waveform_create(NULL, group, type, amplitude, frequency, out_waveform);
}

result waveform_set_group(audio_waveform * waveform, audio_group * group) {
    if (!waveform) {
        return RESULT_INVALID_ARGS;
    }

    return move_to_group(waveform->device, &waveform->node, &waveform->group, group, "waveform_set_group");
}

audio_group * waveform_get_group(audio_waveform * waveform) {
    return waveform ? waveform->group : NULL;
}

void waveform_destroy(audio_waveform * waveform) {
    if (!waveform) {
        return;
    }

    ma_data_source_node_uninit(&waveform->node, NULL);
    ma_waveform_uninit(&waveform->waveform);
    release_group(waveform->group);
    release_device(waveform->device);
    free(waveform);
}

result waveform_start(audio_waveform * waveform) {
    if (!waveform) {
        return RESULT_INVALID_ARGS;
    }

    return _result(ma_node_set_state(&waveform->node, ma_node_state_started));
}

result waveform_stop(audio_waveform * waveform) {
    if (!waveform) {
        return RESULT_INVALID_ARGS;
    }

    return _result(ma_node_set_state(&waveform->node, ma_node_state_stopped));
}

int waveform_is_playing(audio_waveform * waveform) {
    return (waveform && ma_node_get_state(&waveform->node) == ma_node_state_started) ? 1 : 0;
}

void waveform_set_type(audio_waveform * waveform, waveform_type type) {
    ma_waveform_type ma_type;
    if (waveform && to_ma_waveform_type(type, &ma_type)) {
        waveform->type = type;
        ma_waveform_set_type(&waveform->waveform, ma_type);
    }
}

waveform_type waveform_get_type(audio_waveform * waveform) {
    return waveform ? waveform->type : WAVEFORM_TYPE_SINE;
}

void waveform_set_amplitude(audio_waveform * waveform, float amplitude) {
    if (waveform) {
        waveform->amplitude = amplitude;
        ma_waveform_set_amplitude(&waveform->waveform, (double)amplitude);
    }
}

float waveform_get_amplitude(audio_waveform * waveform) {
    return waveform ? waveform->amplitude : 0.0f;
}

void waveform_set_frequency(audio_waveform * waveform, float frequency) {
    if (waveform) {
        waveform->frequency = frequency;
        ma_waveform_set_frequency(&waveform->waveform, (double)frequency);
    }
}

float waveform_get_frequency(audio_waveform * waveform) {
    return waveform ? waveform->frequency : 0.0f;
}
