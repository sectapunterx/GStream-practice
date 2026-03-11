#include <gst/gst.h>
#include <csignal>

GstElement* pipeline;

static void sigint_handler(int signum) {
    g_print("Received SIGINT, stopping pipeline.\n");
    gst_element_send_event(pipeline, gst_event_new_eos());
}

static void on_pad_added(GstElement* element, GstPad* pad, gpointer data) {
    gchar* name = gst_pad_get_name(pad);

    GstElement* target = NULL;

    if (g_str_has_prefix(name, "audio")) {
        target = gst_bin_get_by_name(GST_BIN(pipeline), "audio_queue");

        GstPad* sinkpad = gst_element_get_static_pad(target, "sink");
        if (gst_pad_link(pad, sinkpad) != GST_PAD_LINK_OK) {
            g_printerr("Failed to link demuxer audio pad to audio_queue\n");
        }
        gst_object_unref(sinkpad);
    } else if (g_str_has_prefix(name, "video")) {
        target = gst_bin_get_by_name(GST_BIN(pipeline), "video_queue");

        GstPad* sinkpad = gst_element_get_static_pad(target, "sink");
        if (gst_pad_link(pad, sinkpad) != GST_PAD_LINK_OK) {
            g_printerr("Failed to link demuxer video pad to video_queue\n");
        }
        gst_object_unref(sinkpad);
    }

    GstCaps* caps = gst_pad_query_caps(pad, NULL);
    gchar* caps_str = gst_caps_to_string(caps);
    g_print("Pad caps [%s]: %s\n", name, caps_str);
    g_free(caps_str);
    gst_caps_unref(caps);

    if (target) {
        gst_object_unref(target);
    }

    g_free(name);
}

int main(int argc, char* argv[]) {
    gst_init(&argc, &argv);

    if (argc < 3) {
        g_printerr("Usage: %s <input.webm> <output.avi>\n", argv[0]);
        return -1;
    }

    pipeline = gst_pipeline_new("my_pipeline");

    GstElement* source = gst_element_factory_make("filesrc", "source");
    GstElement* demuxer = gst_element_factory_make("matroskademux", "demuxer");
    GstElement* video_queue = gst_element_factory_make("queue", "video_queue");
    GstElement* audio_queue = gst_element_factory_make("queue", "audio_queue");
    GstElement* queue_for_display = gst_element_factory_make("queue", "queue_for_display");
    GstElement* queue_for_file = gst_element_factory_make("queue", "queue_for_file");
    GstElement* video_encoder = gst_element_factory_make("jpegenc", "video_encoder");
    GstElement* video_decoder = gst_element_factory_make("vp9dec", "video_decoder");
    GstElement* audio_decoder = gst_element_factory_make("opusdec", "audio_decoder");
    GstElement* audio_convert = gst_element_factory_make("audioconvert", "audio_convert");
    GstElement* video_sink = gst_element_factory_make("autovideosink", "video_sink");
    GstElement* tee = gst_element_factory_make("tee", "tee");
    GstElement* avi_mux = gst_element_factory_make("avimux", "avi_mux");
    GstElement* file_sink = gst_element_factory_make("filesink", "file_sink");

    if (!pipeline || !source || !demuxer || !video_queue || !audio_queue ||
        !queue_for_display || !queue_for_file || !video_encoder ||
        !video_decoder || !audio_decoder || !audio_convert ||
        !video_sink || !tee || !avi_mux || !file_sink) {
        g_printerr("One or more elements could not be created.\n");
        return -1;
    }

    g_print("All elements created successfully.\n");

    g_object_set(video_encoder, "quality", 100, NULL);
    g_object_set(source, "location", argv[1], NULL);
    g_object_set(file_sink, "location", argv[2], NULL);

    gst_bin_add_many(GST_BIN(pipeline), source, demuxer, video_queue, audio_queue,
        video_encoder, video_decoder, audio_decoder, audio_convert,
        video_sink, tee, queue_for_display, queue_for_file, avi_mux, file_sink, NULL);

    gst_element_link(source, demuxer);
    gst_element_link_many(video_queue, video_decoder, tee, NULL);
    gst_element_link_many(tee, queue_for_display, video_sink, NULL);
    gst_element_link_many(tee, queue_for_file, video_encoder, avi_mux, NULL);
    gst_element_link_many(audio_queue, audio_decoder, audio_convert, avi_mux, NULL);
    gst_element_link(avi_mux, file_sink);

    g_signal_connect(demuxer, "pad-added", G_CALLBACK(on_pad_added), NULL);

    signal(SIGINT, sigint_handler);

    gst_element_set_state(pipeline, GST_STATE_PLAYING);

    GstBus* bus = gst_element_get_bus(pipeline);
    GstMessage* msg = gst_bus_timed_pop_filtered(bus, GST_CLOCK_TIME_NONE,
        (GstMessageType)(GST_MESSAGE_ERROR | GST_MESSAGE_EOS));

    if (msg != NULL) {
        GError* err;
        gchar* debug_info;

        switch (GST_MESSAGE_TYPE(msg)) {
        case GST_MESSAGE_ERROR:
            gst_message_parse_error(msg, &err, &debug_info);
            g_printerr("Error received from element %s: %s\n",
                GST_OBJECT_NAME(msg->src), err->message);
            g_printerr("Debugging information: %s\n",
                debug_info ? debug_info : "none");
            g_clear_error(&err);
            g_free(debug_info);
            break;
        case GST_MESSAGE_EOS:
            g_print("End-Of-Stream reached.\n");
            break;
        default:
            g_printerr("Unexpected message received.\n");
            break;
        }
        gst_message_unref(msg);
    }

    gst_object_unref(bus);
    gst_element_set_state(pipeline, GST_STATE_NULL);
    gst_object_unref(pipeline);

    return 0;
}
