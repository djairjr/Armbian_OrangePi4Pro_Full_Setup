// LD_PRELOAD ioctl profiler for the PowerVR DRM driver: once per second prints counts and time per ioctl,
// jobs submitted per type, bytes of buffer objects created. Diagnostic only, not for packaging.
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/ioctl.h>
#include <sys/syscall.h>

struct arr { uint32_t stride, count; uint64_t array; };
struct job { uint32_t type, ctx, flags, len; uint64_t cs; struct arr sync; };
struct cbo { uint64_t size; uint32_t handle; uint32_t pad; uint64_t flags; };

#define NSLOT 256
static struct { uint64_t n, ns; } slot[NSLOT];
static uint64_t jobs[8], jobbytes[8], bo_n, bo_bytes, nsubmit;
static double last; static int seqn; static uint64_t seq_t0;
static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
static FILE *out;
static int (*real)(int, unsigned long, ...);

static uint64_t now_ns(void){ struct timespec t; clock_gettime(CLOCK_MONOTONIC,&t); return t.tv_sec*1000000000ull+t.tv_nsec; }

static void dump(uint64_t t)
{
  fprintf(out, "T=%.1f ", t/1e9);
  fprintf(out, "submits=%lu jobs[geom=%lu frag=%lu comp=%lu xfer=%lu] cs_bytes[g=%lu f=%lu] create_bo=%lu bytes=%lu |",
          nsubmit, jobs[0], jobs[1], jobs[2], jobs[3], jobbytes[0], jobbytes[1], bo_n, bo_bytes);
  for (int i = 0; i < NSLOT; i++)
    if (slot[i].n) fprintf(out, " d%02x:%lu/%.1fms", i, slot[i].n, slot[i].ns/1e6);
  fprintf(out, "\n"); fflush(out);
  memset(slot,0,sizeof slot); memset(jobs,0,sizeof jobs); memset(jobbytes,0,sizeof jobbytes);
  bo_n = bo_bytes = nsubmit = 0;
}

int ioctl(int fd, unsigned long req, ...)
{
  va_list ap; va_start(ap, req); void *arg = va_arg(ap, void *); va_end(ap);
  if (!real) { real = dlsym(RTLD_NEXT, "ioctl"); const char *p = getenv("IOSHIM_OUT"); out = fopen(p ? p : "/tmp/ioshim.log", "w"); seq_t0 = now_ns() + 4000000000ull; }
  unsigned nr = req & 0xff, type = (req >> 8) & 0xff;
  uint64_t t0 = now_ns();
  if (type == 'd') {
    pthread_mutex_lock(&mu);
    if (nr == 0x41) { struct cbo *c = arg; bo_n++; bo_bytes += c->size; }
    if (nr == 0x4d) {
      struct arr *a = arg; nsubmit++;
      for (uint32_t i = 0; i < a->count && a->stride >= sizeof(struct job); i++) {
        struct job *j = (struct job *)((uintptr_t)a->array + (uintptr_t)i * a->stride);
        if (j->type < 8) { jobs[j->type]++; jobbytes[j->type] += j->len; }
        if (getenv("IOSHIM_SEQ") && seqn < 120 && now_ns() > seq_t0) { seqn++; fprintf(out, "SEQ tid=%ld sub=%lu type=%u len=%u flags=0x%x\n", (long)gettid(), nsubmit, j->type, j->len, j->flags); }
      }
    }
    pthread_mutex_unlock(&mu);
  }
  int r = real(fd, req, arg);
  uint64_t t1 = now_ns();
  if (type == 'd' || (type == 'd')) {
    pthread_mutex_lock(&mu);
    slot[nr].n++; slot[nr].ns += t1 - t0;
    if (!last) last = t1;
    if (t1 - last >= 1000000000ull) { dump(t1); last = t1; }
    pthread_mutex_unlock(&mu);
  }
  return r;
}
