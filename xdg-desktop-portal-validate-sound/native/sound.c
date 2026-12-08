/* Tells the format of a sound with GStreamer's discoverer, the way
 * xdg-desktop-portal's validator does: one stream, raw in WAV or alone in
 * an Ogg container, and WAV PCM, Vorbis or Opus.
 *
 * sound_discover writes into `out`, NUL terminated, the format name (and
 * returns 0) or the message to print (and returns 1). */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "foundation/library.h"

typedef struct {
    uint32_t domain;
    int code;
    char *message;
} GError;

typedef struct GList {
    void *data;
    struct GList *next;
    struct GList *prev;
} GList;

typedef void GstDiscoverer;
typedef void GstDiscovererInfo;
typedef void GstDiscovererStreamInfo;
typedef void GstCaps;
typedef void GstStructure;

enum {
    DISCOVERER_OK = 0,
    DISCOVERER_URI_INVALID = 1,
    DISCOVERER_ERROR = 2,
    DISCOVERER_TIMEOUT = 3,
    DISCOVERER_BUSY = 4,
    DISCOVERER_MISSING_PLUGINS = 5
};

extern void gst_init(int *argc, char ***argv);
extern GstDiscoverer *gst_discoverer_new(uint64_t timeout, GError **error);
extern GstDiscovererInfo *gst_discoverer_discover_uri(GstDiscoverer *discoverer, const char *uri,
                                                      GError **error);
extern int gst_discoverer_info_get_result(const GstDiscovererInfo *info);
extern const char **gst_discoverer_info_get_missing_elements_installer_details(
    const GstDiscovererInfo *info);
extern GstDiscovererStreamInfo *gst_discoverer_info_get_stream_info(GstDiscovererInfo *info);
extern GstDiscovererStreamInfo *gst_discoverer_stream_info_get_next(GstDiscovererStreamInfo *info);
extern GstCaps *gst_discoverer_stream_info_get_caps(GstDiscovererStreamInfo *info);
extern GList *gst_discoverer_container_info_get_streams(GstDiscovererStreamInfo *info);
extern size_t gst_discoverer_container_info_get_type(void);
extern size_t gst_discoverer_audio_info_get_type(void);
extern int g_type_check_instance_is_a(void *instance, size_t type);
extern int gst_caps_is_fixed(const GstCaps *caps);
extern unsigned int gst_caps_get_size(const GstCaps *caps);
extern GstStructure *gst_caps_get_structure(const GstCaps *caps, unsigned int index);
extern int gst_structure_has_name(const GstStructure *structure, const char *name);
extern char *g_strjoinv(const char *separator, char **str_array);
extern void g_free(void *memory);

uint8_t *sound_buffer(uint64_t size) {
    uint8_t *buffer = fdn_alloc(size > 0 ? (size_t)size : 1);
    memset(buffer, 0, size > 0 ? (size_t)size : 1);
    return buffer;
}

void sound_release(uint8_t *buffer) {
    fdn_dealloc(buffer);
}

static int32_t refuse(char *out, uint64_t out_size, const char *message) {
    snprintf(out, out_size, "validate-sound: %s", message);
    return 1;
}

static int32_t discovery_failure(GstDiscovererInfo *info, int result, GError *error, char *out,
                                 uint64_t out_size) {
    if (result == DISCOVERER_URI_INVALID)
        abort();
    if (result == DISCOVERER_ERROR) {
        snprintf(out, out_size, "validate-sound: Couldn't discover media type: %s",
                 error != NULL ? error->message : "");
        return 1;
    }
    if (result == DISCOVERER_TIMEOUT)
        return refuse(out, out_size, "Couldn't discover media type: Timeout");
    if (result == DISCOVERER_BUSY)
        return refuse(out, out_size, "Couldn't discover media type: Busy");
    char *details =
        g_strjoinv("\n", (char **)gst_discoverer_info_get_missing_elements_installer_details(info));
    snprintf(out, out_size, "validate-sound: Couldn't discover media type: Missing plugins: %s",
             details);
    g_free(details);
    return 1;
}

static const char *audio_format(GstDiscovererStreamInfo *audio, char *out, uint64_t out_size,
                                int32_t *code) {
    if (!g_type_check_instance_is_a(audio, gst_discoverer_audio_info_get_type()))
        return NULL;
    GstCaps *caps = gst_discoverer_stream_info_get_caps(audio);
    if (!gst_caps_is_fixed(caps) || gst_caps_get_size(caps) != 1) {
        *code = refuse(out, out_size, "Media format is to complex");
        return NULL;
    }
    GstStructure *structure = gst_caps_get_structure(caps, 0);
    if (gst_structure_has_name(structure, "audio/x-wav"))
        return "wav/pcm";
    if (gst_structure_has_name(structure, "audio/x-vorbis"))
        return "ogg/vorbis";
    if (gst_structure_has_name(structure, "audio/x-opus"))
        return "ogg/opus";
    return NULL;
}

static GstDiscovererStreamInfo *single_audio(GstDiscovererStreamInfo *stream, char *out,
                                             uint64_t out_size, int32_t *code) {
    if (!g_type_check_instance_is_a(stream, gst_discoverer_container_info_get_type()))
        return stream;
    GstCaps *container = gst_discoverer_stream_info_get_caps(stream);
    GstStructure *structure = gst_caps_get_structure(container, 0);
    if (!gst_caps_is_fixed(container) || gst_caps_get_size(container) != 1) {
        *code = refuse(out, out_size, "The media format is to complex");
        return NULL;
    }
    if (!gst_structure_has_name(structure, "audio/ogg")) {
        *code = refuse(out, out_size, "Unsupported container format");
        return NULL;
    }
    GList *streams = gst_discoverer_container_info_get_streams(stream);
    if (streams->next != NULL) {
        *code = refuse(out, out_size, "Only a single stream is allowed");
        return NULL;
    }
    return streams->data;
}

int32_t sound_discover(int32_t descriptor, uint8_t *out, uint64_t out_size) {
    char *text = (char *)out;
    GError *error = NULL;
    char uri[64];

    gst_init(NULL, NULL);
    GstDiscoverer *discoverer = gst_discoverer_new(1000000000, &error);
    if (discoverer == NULL) {
        snprintf(text, out_size, "validate-sound: Failed to create gstreamer discoverer: %s",
                 error->message);
        return 1;
    }
    snprintf(uri, sizeof uri, "file:///proc/self/fd/%d", descriptor);
    GstDiscovererInfo *info = gst_discoverer_discover_uri(discoverer, uri, &error);
    int result = gst_discoverer_info_get_result(info);
    if (result != DISCOVERER_OK)
        return discovery_failure(info, result, error, text, out_size);
    GstDiscovererStreamInfo *stream = gst_discoverer_info_get_stream_info(info);
    if (stream == NULL)
        return refuse(text, out_size, "Contains a invalid stream");
    if (gst_discoverer_stream_info_get_next(stream) != NULL)
        return refuse(text, out_size, "Only a single stream is allowed");
    int32_t code = 0;
    GstDiscovererStreamInfo *audio = single_audio(stream, text, out_size, &code);
    if (code != 0)
        return code;
    const char *format = audio_format(audio, text, out_size, &code);
    if (code != 0)
        return code;
    if (format == NULL)
        return refuse(text, out_size, "Unsupported sound format");
    snprintf(text, out_size, "%s", format);
    return 0;
}
