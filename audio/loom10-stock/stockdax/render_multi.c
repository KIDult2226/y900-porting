// SPDX-License-Identifier: GPL-2.0-only
/* Offline SPA filter-graph test harness with optional extra output taps.
 * stdin: interleaved stereo float32. stdout: interleaved N-channel float32.
 * Not a realtime node: only the exact graph JSON and installed SPA factory. */
#include <pipewire/pipewire.h>
#include <spa/filter-graph/filter-graph.h>
#include <spa/param/audio/raw.h>
#include <spa/support/plugin.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check(int res, const char *step)
{
    if (res < 0) {
        fprintf(stderr, "%s: %s\n", step, strerror(-res));
        exit(1);
    }
}

int main(int argc, char **argv)
{
    enum { MAX_BLOCK = 2048, MAX_OUT = 32 };
    if (argc != 4) return 2;
    int quantum = atoi(argv[2]);
    int channels = atoi(argv[3]);
    if (quantum <= 0 || quantum > MAX_BLOCK || channels < 2 || channels > MAX_OUT) return 2;
    char noutputs[8];
    snprintf(noutputs, sizeof noutputs, "%d", channels);
    pw_init(NULL, NULL);
    struct pw_main_loop *loop = pw_main_loop_new(NULL);
    if (!loop) return 1;
    struct pw_context *context = pw_context_new(pw_main_loop_get_loop(loop),
        pw_properties_new(PW_KEY_CONFIG_NAME, "client.conf", NULL), 0);
    if (!context) { perror("pw_context_new"); return 1; }
    struct spa_handle *handle = pw_context_load_spa_handle(context, "filter.graph", &SPA_DICT_ITEMS(
        SPA_DICT_ITEM(SPA_KEY_LIBRARY_NAME, "filter-graph/libspa-filter-graph"),
        SPA_DICT_ITEM("clock.quantum-limit", "8192"),
        SPA_DICT_ITEM("filter-graph.n_inputs", "2"),
        SPA_DICT_ITEM("filter-graph.n_outputs", noutputs),
        SPA_DICT_ITEM("filter.graph", argv[1])));
    if (!handle) { perror("load filter.graph"); return 1; }
    void *iface;
    check(spa_handle_get_interface(handle, SPA_TYPE_INTERFACE_FilterGraph, &iface), "interface");
    struct spa_filter_graph *graph = iface;
    check(spa_filter_graph_activate(graph, &SPA_DICT_ITEMS(SPA_DICT_ITEM(SPA_KEY_AUDIO_RATE, "48000"))), "activate");
    float *data = calloc((size_t)quantum * 2, sizeof *data);
    float *in[2], *out[MAX_OUT];
    const void *inputs[2] = { NULL, NULL };
    void *outputs[MAX_OUT];
    int ok = data != NULL;
    for (int c = 0; c < 2 && ok; c++) { in[c] = calloc(quantum, sizeof **in); ok = in[c] != NULL; }
    for (int c = 0; c < channels && ok; c++) { out[c] = calloc(quantum, sizeof **out); outputs[c] = out[c]; ok = out[c] != NULL; }
    if (!ok) return 1;
    inputs[0] = in[0]; inputs[1] = in[1];
    size_t n;
    while ((n = fread(data, sizeof data[0] * 2, quantum, stdin))) {
        for (size_t i = 0; i < n; ++i) {
            in[0][i] = data[2*i];
            in[1][i] = data[2*i+1];
        }
        check(spa_filter_graph_process(graph, inputs, outputs, n), "process");
        for (size_t i = 0; i < n; ++i)
            for (int c = 0; c < channels; ++c) data[2*i + c] = out[c][i];
        if (fwrite(data, sizeof data[0] * channels, n, stdout) != n) return 1;
    }
    check(spa_filter_graph_deactivate(graph), "deactivate");
    pw_unload_spa_handle(handle);
    pw_context_destroy(context);
    pw_main_loop_destroy(loop);
    pw_deinit();
    return ferror(stdin) || fflush(stdout);
}
