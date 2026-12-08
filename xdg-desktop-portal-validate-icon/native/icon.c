/* Decodes an icon with gdk-pixbuf, the loader xdg-desktop-portal's
 * validator uses, so that every format and size check sees the image the
 * same way.
 *
 * icon_decode writes into `out`, NUL terminated, either the format name,
 * width and height on three lines (and returns 0) or what went wrong (and
 * returns 1 when the loader failed, 2 when it made no image, 3 when it
 * could not name the format). */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "foundation/library.h"

typedef struct {
    uint32_t domain;
    int code;
    char *message;
} GError;

typedef struct GdkPixbufLoader GdkPixbufLoader;
typedef struct GdkPixbuf GdkPixbuf;
typedef struct GdkPixbufFormat GdkPixbufFormat;

extern GdkPixbufLoader *gdk_pixbuf_loader_new(void);
extern int gdk_pixbuf_loader_write(GdkPixbufLoader *loader, const unsigned char *buf,
                                   size_t count, GError **error);
extern int gdk_pixbuf_loader_close(GdkPixbufLoader *loader, GError **error);
extern GdkPixbuf *gdk_pixbuf_loader_get_pixbuf(GdkPixbufLoader *loader);
extern GdkPixbufFormat *gdk_pixbuf_loader_get_format(GdkPixbufLoader *loader);
extern char *gdk_pixbuf_format_get_name(GdkPixbufFormat *format);
extern int gdk_pixbuf_get_width(const GdkPixbuf *pixbuf);
extern int gdk_pixbuf_get_height(const GdkPixbuf *pixbuf);
extern void g_object_unref(void *object);
extern void g_error_free(GError *error);
extern void g_free(void *memory);

uint8_t *icon_buffer(uint64_t size) {
    uint8_t *buffer = fdn_alloc(size > 0 ? (size_t)size : 1);
    memset(buffer, 0, size > 0 ? (size_t)size : 1);
    return buffer;
}

void icon_release(uint8_t *buffer) {
    fdn_dealloc(buffer);
}

static int32_t failed(int32_t code, GError *error, char *out, uint64_t out_size) {
    snprintf(out, out_size, "%s", error != NULL && error->message != NULL ? error->message : "");
    if (error != NULL)
        g_error_free(error);
    return code;
}

int32_t icon_decode(const uint8_t *data, uint64_t size, uint8_t *out, uint64_t out_size) {
    char *text = (char *)out;
    GError *error = NULL;
    GdkPixbufLoader *loader = gdk_pixbuf_loader_new();
    if (!gdk_pixbuf_loader_write(loader, data, (size_t)size, &error)) {
        gdk_pixbuf_loader_close(loader, NULL);
        g_object_unref(loader);
        return failed(1, error, text, out_size);
    }
    if (!gdk_pixbuf_loader_close(loader, &error)) {
        g_object_unref(loader);
        return failed(1, error, text, out_size);
    }
    GdkPixbuf *pixbuf = gdk_pixbuf_loader_get_pixbuf(loader);
    if (pixbuf == NULL) {
        g_object_unref(loader);
        return failed(2, NULL, text, out_size);
    }
    GdkPixbufFormat *format = gdk_pixbuf_loader_get_format(loader);
    if (format == NULL) {
        g_object_unref(loader);
        return failed(3, NULL, text, out_size);
    }
    char *name = gdk_pixbuf_format_get_name(format);
    snprintf(text, out_size, "%s\n%d\n%d", name, gdk_pixbuf_get_width(pixbuf),
             gdk_pixbuf_get_height(pixbuf));
    g_free(name);
    g_object_unref(loader);
    return 0;
}
