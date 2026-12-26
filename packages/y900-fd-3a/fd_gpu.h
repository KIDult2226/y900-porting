// SPDX-License-Identifier: GPL-2.0-only
#ifndef Y900_FD_GPU_H
#define Y900_FD_GPU_H

#include <stddef.h>

struct fd_gpu;

/* Create an offscreen EGL/GLES2 renderer for w x h NV12 preview frames.
 * Returns NULL and fills err on failure; callers fall back to CPU. */
struct fd_gpu *fd_gpu_create(int w, int h, char *err, size_t elen);
void fd_gpu_destroy(struct fd_gpu *g);

/* Convert NV12 (row stride bpl) to top-down BGRA with the same coring
 * unsharp + local/global tone mapping parameters as the CPU still path.
 * flipx/flipy implement the provider's 180-degree / mirror contract. */
int fd_gpu_process(struct fd_gpu *g, const unsigned char *nv, int w, int h,
                   int bpl, int flipx, int flipy, double sharpen,
                   double thresh, double ltm, double tone, double radius,
                   unsigned char *dst);

/* Zero-copy variant: import two linear R8 dma-bufs (Y plane and interleaved
 * UV plane) as EGLImages and render directly with the same shader/pipeline.
 * y_pitch/uv_pitch are byte pitches; UV is w x h/2.  Returns 0 on success. */
int fd_gpu_process_dmabuf(struct fd_gpu *g, int y_fd, int uv_fd,
                          int w, int h, int y_pitch, int uv_pitch,
                          int flipx, int flipy, double sharpen,
                          double thresh, double ltm, double tone,
                          double radius, unsigned char *dst);

/* Single-plane NV12 V4L2 dma-buf variant (Y at offset 0, UV at uv_offset,
 * both with the same byte pitch).  Zero-copy for the provider preview path. */
int fd_gpu_process_nv12_dmabuf(struct fd_gpu *g, int nv_fd, int w, int h,
                               int pitch, size_t uv_offset, int flipx,
                               int flipy, double sharpen, double thresh,
                               double ltm, double tone, double radius,
                               unsigned char *dst);

/* Full-resolution still post-processing on the same EGL/GLES2 context:
 * bilateral luma denoise (5x5), 3x3 chroma denoise, LTM/GTM tone curve and
 * coring unsharp, writing NV12 in place.  gain_x drives the same gain-adaptive
 * strengths as the CPU still path.  Returns 0 on success. */
int fd_gpu_process_still_nv12(struct fd_gpu *g, unsigned char *nv, int w,
                              int h, int bpl, double gain_x, double denoise,
                              double chroma_nr, double sharpen, double thresh,
                              double ltm, double tone, double radius);

/* Host/board smoke test; returns 0 if GPU is unavailable (SKIP). */
int fd_gpu_selftest(void);

#endif
