#include <gtk/gtk.h>
#include <stdio.h>
#include <webkit2/webkit2.h>

typedef struct {
    GMainLoop *loop;
    int result;
    gboolean finished;
} Probe;

static void finish_probe(Probe *probe, int result)
{
    if (probe->finished)
        return;
    probe->finished = TRUE;
    probe->result = result;
    g_main_loop_quit(probe->loop);
}

static void javascript_finished(GObject *object, GAsyncResult *result, gpointer data)
{
    Probe *probe = data;
    GError *error = NULL;
    JSCValue *value = webkit_web_view_evaluate_javascript_finish(
        WEBKIT_WEB_VIEW(object), result, &error);
    if (error) {
        g_printerr("JavaScript evaluation failed: %s\n", error->message);
        g_error_free(error);
        finish_probe(probe, 1);
        return;
    }

    char *dimensions = jsc_value_to_string(value);
    unsigned int width = 0;
    unsigned int height = 0;
    if (sscanf(dimensions, "%ux%u", &width, &height) != 2 || width == 0 || height == 0) {
        g_printerr("JPEG XL image did not decode: %s\n", dimensions);
        g_free(dimensions);
        g_object_unref(value);
        finish_probe(probe, 1);
        return;
    }

    g_print("decoded %ux%u\n", width, height);
    g_free(dimensions);
    g_object_unref(value);
    finish_probe(probe, 0);
}

static void load_changed(WebKitWebView *web_view, WebKitLoadEvent event, gpointer data)
{
    if (event != WEBKIT_LOAD_FINISHED)
        return;

    const char *script =
        "const image = document.getElementById('probe');"
        "`${image.naturalWidth}x${image.naturalHeight}`;";
    webkit_web_view_evaluate_javascript(
        web_view, script, -1, NULL, NULL, NULL, javascript_finished, data);
}

static gboolean load_failed(WebKitWebView *web_view, WebKitLoadEvent event,
                            const char *uri, GError *error, gpointer data)
{
    (void)web_view;
    (void)event;
    g_printerr("Failed to load %s: %s\n", uri, error->message);
    finish_probe(data, 1);
    return TRUE;
}

static gboolean timed_out(gpointer data)
{
    g_printerr("Timed out waiting for JPEG XL decoding\n");
    finish_probe(data, 1);
    return G_SOURCE_REMOVE;
}

int main(int argc, char **argv)
{
    if (argc != 2) {
        g_printerr("Usage: %s PATH_TO_JXL\n", argv[0]);
        return 2;
    }

    gtk_init(&argc, &argv);

    GError *error = NULL;
    char *uri = g_filename_to_uri(argv[1], NULL, &error);
    if (!uri) {
        g_printerr("Invalid image path: %s\n", error->message);
        g_error_free(error);
        return 2;
    }
    char *escaped_uri = g_markup_escape_text(uri, -1);
    char *html = g_strdup_printf("<img id=\"probe\" src=\"%s\">", escaped_uri);

    GtkWidget *window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    GtkWidget *web_view = webkit_web_view_new();
    gtk_container_add(GTK_CONTAINER(window), web_view);
    gtk_widget_show_all(window);

    Probe probe = {g_main_loop_new(NULL, FALSE), 1, FALSE};
    g_signal_connect(web_view, "load-changed", G_CALLBACK(load_changed), &probe);
    g_signal_connect(web_view, "load-failed", G_CALLBACK(load_failed), &probe);
    g_timeout_add_seconds(15, timed_out, &probe);
    webkit_web_view_load_html(WEBKIT_WEB_VIEW(web_view), html, "file:///");
    g_main_loop_run(probe.loop);

    g_main_loop_unref(probe.loop);
    gtk_widget_destroy(window);
    g_free(html);
    g_free(escaped_uri);
    g_free(uri);
    return probe.result;
}
