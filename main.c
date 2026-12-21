/* CoolPulse by Samdsr0971
   PS5 temperature + fan monitor payload.
   Read-only: it never changes fan settings, it only reports them. */

#include <fcntl.h>
#include <signal.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

/* libkernel_sys sensor calls (present in the ps5-payload-sdk stubs) */
int sceKernelGetCpuTemperature(int *out_celsius);
int sceKernelGetSocSensorTemperature(int channel, int *out_celsius);
int sceKernelGetCurrentFanDuty(uint16_t *out_raw, uint64_t *out_extra);

typedef struct {
  char pad[45];
  char message[3075];
} notification_request_t;

int sceKernelSendNotificationRequest(int device, notification_request_t *req,
                                     size_t size, int blocking);

#define LOG_DIR "/data/CoolPulse"
#define LOG_FILE LOG_DIR "/coolpulse.log"
#define PID_FILE LOG_DIR "/coolpulse.pid"

static void notify(const char *fmt, ...) {
  notification_request_t req;
  va_list ap;
  memset(&req, 0, sizeof(req));
  va_start(ap, fmt);
  vsnprintf(req.message, sizeof(req.message), fmt, ap);
  va_end(ap);
  sceKernelSendNotificationRequest(0, &req, sizeof(req), 0);
}

static void log_line(const char *line) {
  FILE *f = fopen(LOG_FILE, "a");
  if (!f) return;
  time_t now = time(NULL);
  struct tm tmv;
  localtime_r(&now, &tmv);
  fprintf(f, "%04d-%02d-%02d %02d:%02d:%02d %s\n", tmv.tm_year + 1900,
          tmv.tm_mon + 1, tmv.tm_mday, tmv.tm_hour, tmv.tm_min, tmv.tm_sec,
          line);
  fclose(f);
}

/* Stop a previous copy of ourselves so only one monitor runs. */
static void stop_previous(void) {
  FILE *f = fopen(PID_FILE, "r");
  if (f) {
    long old = 0;
    if (fscanf(f, "%ld", &old) == 1 && old > 1 && old != (long)getpid())
      kill((pid_t)old, SIGTERM);
    fclose(f);
  }
  f = fopen(PID_FILE, "w");
  if (f) {
    fprintf(f, "%ld\n", (long)getpid());
    fclose(f);
  }
}

typedef struct {
  int cpu_c, soc_c, ssd_c; /* -1 = sensor unavailable */
  int fan_percent;         /* -1 = unavailable */
  unsigned fan_raw;
} reading_t;

static int read_temp(int (*fn)(int *)) {
  int v = -1;
  if (fn(&v) != 0 || v < 0 || v > 130) return -1;
  return v;
}

static int read_soc(int channel) {
  int v = -1;
  if (sceKernelGetSocSensorTemperature(channel, &v) != 0 || v < 0 || v > 130)
    return -1;
  return v;
}

static reading_t sample(void) {
  reading_t r;
  r.cpu_c = read_temp(sceKernelGetCpuTemperature);
  r.soc_c = read_soc(0);
  r.ssd_c = read_soc(2);
  r.fan_percent = -1;
  r.fan_raw = 0;

  uint16_t raw = 0;
  uint64_t extra = 0;
  if (sceKernelGetCurrentFanDuty(&raw, &extra) == 0 && raw <= 1024) {
    r.fan_raw = raw;
    r.fan_percent = (int)((raw * 100u) / 1024u);
  }
  return r;
}

static void fmt_temp(char *dst, size_t n, const char *name, int c) {
  if (c >= 0)
    snprintf(dst, n, "%s %dC", name, c);
  else
    snprintf(dst, n, "%s n/a", name);
}

int main(void) {
  mkdir(LOG_DIR, 0777);
  stop_previous();
  log_line("CoolPulse started");
  notify("CoolPulse by Samdsr0971\nTemperature + fan monitor started");

  int tick = 0;
  for (;;) {
    reading_t r = sample();
    char cpu[24], soc[24], ssd[24], fan[32], line[160];
    fmt_temp(cpu, sizeof(cpu), "CPU", r.cpu_c);
    fmt_temp(soc, sizeof(soc), "SoC", r.soc_c);
    fmt_temp(ssd, sizeof(ssd), "SSD", r.ssd_c);
    if (r.fan_percent >= 0)
      snprintf(fan, sizeof(fan), "Fan %d%% (raw %u)", r.fan_percent,
               r.fan_raw);
    else
      snprintf(fan, sizeof(fan), "Fan n/a");

    snprintf(line, sizeof(line), "%s | %s | %s | %s", cpu, soc, ssd, fan);
    log_line(line);
    printf("[CoolPulse] %s\n", line);

    /* On-screen toast once a minute, log every 10 seconds. */
    if (tick % 6 == 0 && tick > 0) notify("CoolPulse\n%s", line);

    /* Hot warning, at most once per 5 minutes. */
    int hottest = r.cpu_c > r.soc_c ? r.cpu_c : r.soc_c;
    if (hottest >= 85 && tick % 30 == 0)
      notify("CoolPulse warning\nConsole is hot: %s | %s", cpu, soc);

    tick++;
    sleep(10);
  }
  return 0;
}
