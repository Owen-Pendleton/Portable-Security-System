/*
 * pss: user CLI (DESIGN.md Section 7). `pss events` reads the event log
 * straight from disk (read-only, through the store's scanner). `pss status`
 * reads the status file the hub rewrites every second in $PSS_RUN_DIR; if
 * the file is missing or old, the hub is reported NOT RUNNING.
 */
#include "analysis/arm.h"
#include "common/time.h"
#include "common/util.h"
#include "store/clip.h"
#include "store/evlog.h"

#include <errno.h>
#include <fcntl.h>
#include <getopt.h>
#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define MAX_OPEN 16

struct print_ctx {
	int clips_fd;
	int all;
	uint64_t events, boots, stats, unknown;
	struct pss_rec_event_open open[MAX_OPEN];	/* ENTRYs opened, not yet closed */
	size_t n_open, open_overflow;
};

static void usage(void)
{
	fprintf(stderr, "usage: pss events [--all] [--data=DIR]\n"
			"       pss status\n"
			"  --all   also show per-minute stats records (after the events)\n"
			"  --data  data directory (default $PSS_DATA_DIR or /var/lib/pss)\n"
			"  status  what the hub knows right now; exit 0 if all is ok, else 1\n");
}

static void fmt_wall(char *buf, size_t n, int64_t wall_ns)
{
	time_t t = (time_t)(wall_ns / 1000000000LL);
	struct tm tm;

	if (localtime_r(&t, &tm) == NULL || strftime(buf, n, "%Y-%m-%d %H:%M:%S", &tm) == 0)
		snprintf(buf, n, "%-19s", "(bad time)");
}

static void fmt_dur(char *buf, size_t n, int64_t ns)
{
	int64_t s = (ns + 500000000LL) / 1000000000LL;

	if (s >= 60)
		snprintf(buf, n, "%" PRId64 "m%02" PRId64 "s", s / 60, s % 60);
	else
		snprintf(buf, n, "%" PRId64 "s", s);
}

static int print_visitor(uint32_t seg, uint16_t type, uint16_t ver, const void *p, uint32_t len, void *arg)
{
	struct print_ctx *c = arg;
	char when[32], dur[32], clip[48], where[64];

	(void)seg;
	if (ver != PSS_REC_VER) {
		c->unknown++;
		return 0;
	}
	if (type == PSS_REC_EVENT && len == sizeof(struct pss_rec_event)) {
		struct pss_rec_event ev;

		memcpy(&ev, p, sizeof ev);
		for (size_t i = 0; i < c->n_open; i++) {
			if (c->open[i].event_id == ev.event_id) {
				c->open[i] = c->open[--c->n_open];
				break;
			}
		}
		fmt_wall(when, sizeof when, ev.start_wall_ns);
		if (ev.flags & PSS_EVF_INTERRUPTED)
			snprintf(dur, sizeof dur, "?");
		else
			fmt_dur(dur, sizeof dur, ev.end_mono_ns - ev.start_mono_ns);
		if (ev.n_images > 0 && clip_final_name(clip, sizeof clip, ev.event_id) == 0)
			snprintf(where, sizeof where, faccessat(c->clips_fd, clip, F_OK, 0) == 0
				 ? "clips/%s" : "clips/%s (evicted)", clip);
		else
			snprintf(where, sizeof where, "-");
		printf("%s  %-7s #%-4" PRIu64 " %7s  edges=%-3" PRIu32 " images=%-3" PRIu32 " %s%s%s%s%s\n",
		       when, ev.kind == PSS_EV_MOTION_ONLY ? "MOTION" : ev.kind == PSS_EV_ENTRY ? "ENTRY" : "SOUND",
		       ev.event_id, dur, ev.pir_edges, ev.n_images, where,
		       (ev.flags & PSS_EVF_NO_IMAGES) ? "  [no-images]" : "",
		       (ev.flags & PSS_EVF_AUDIO_OFFLINE) ? "  [audio-offline]" : "",
		       (ev.flags & PSS_EVF_CLOSED_AT_SHUTDOWN) ? "  [closed-at-shutdown]" : "",
		       (ev.flags & PSS_EVF_INTERRUPTED) ? "  [interrupted (power lost)]" : "");
		c->events++;
	} else if (type == PSS_REC_EVENT_OPEN && len == sizeof(struct pss_rec_event_open)) {
		if (c->n_open < MAX_OPEN)
			memcpy(&c->open[c->n_open++], p, sizeof c->open[0]);
		else
			c->open_overflow++;
	} else if (type == PSS_REC_BOOT && len == sizeof(struct pss_rec_boot)) {
		struct pss_rec_boot b;

		memcpy(&b, p, sizeof b);
		fmt_wall(when, sizeof when, b.wall_ns);
		printf("%s  BOOT    #%" PRIu64 "\n", when, b.boot_no);
		c->boots++;
	} else if (type == PSS_REC_ARM && len == sizeof(struct pss_rec_arm)) {
		struct pss_rec_arm a;

		memcpy(&a, p, sizeof a);
		fmt_wall(when, sizeof when, a.wall_ns);
		if (a.label != ARM_LABEL_NONE)
			printf("%s  %-7s #%-4" PRIu64 " entry %s\n", when, arm_state_name(a.state), a.event_id,
			       arm_label_name(a.label));
		else
			printf("%s  %s\n", when, arm_state_name(a.state));
	} else if (type == PSS_REC_STATS && len == sizeof(struct pss_rec_stats)) {
		struct pss_rec_stats s;

		c->stats++;
		if (!c->all)
			return 0;
		memcpy(&s, p, sizeof s);
		fmt_wall(when, sizeof when, s.wall_ns);
		printf("%s  stats   edges=%" PRIu64 " bursts=%" PRIu64 " cam_fail=%" PRIu64
		       " mic_frames=%" PRIu64 " sensors=%s%s%s\n",
		       when, s.pir_edges, s.cam_bursts, s.cam_failures, s.mic_frames,
		       (s.sensors_ok & (1u << 1)) ? "pir " : "", (s.sensors_ok & (1u << 2)) ? "cam " : "",
		       (s.sensors_ok & (1u << 3)) ? "mic" : "");
	} else {
		c->unknown++;
	}
	return 0;
}

/* --- pss status ---------------------------------------------------------- */

#define STATUS_STALE_S 5	/* the hub rewrites the file every second */

struct status {
	int64_t mono_ns, up_s, seen_s[3], pir_rise_s;
	int pir_now;
	char arm[24], state[3][16], event[64];
};

static void copy_val(char *dst, size_t n, const char *v)
{
	snprintf(dst, n, "%s", v);
}

static void status_parse(char *buf, struct status *s)
{
	static const char *const names[3] = { "pird", "camd", "micd" };
	char *save = NULL;

	for (char *line = strtok_r(buf, "\n", &save); line != NULL; line = strtok_r(NULL, "\n", &save)) {
		char *v = strchr(line, '=');

		if (v == NULL)
			continue;
		*v++ = '\0';
		if (strcmp(line, "mono_ns") == 0)
			s->mono_ns = strtoll(v, NULL, 10);
		else if (strcmp(line, "up_s") == 0)
			s->up_s = strtoll(v, NULL, 10);
		else if (strcmp(line, "arm") == 0)
			copy_val(s->arm, sizeof s->arm, v);
		else if (strcmp(line, "pir_now") == 0)
			s->pir_now = atoi(v);
		else if (strcmp(line, "pir_rise_s") == 0)
			s->pir_rise_s = strtoll(v, NULL, 10);
		else if (strcmp(line, "event") == 0)
			copy_val(s->event, sizeof s->event, v);
		for (int i = 0; i < 3; i++) {
			size_t k = strlen(names[i]);

			if (strcmp(line, names[i]) == 0)
				copy_val(s->state[i], sizeof s->state[i], v);
			else if (strncmp(line, names[i], k) == 0 && strcmp(line + k, "_seen_s") == 0)
				s->seen_s[i] = strtoll(v, NULL, 10);
		}
	}
}

/* One sensor line; returns 1 if it is ok. */
static int status_sensor(const char *label, const struct status *s, int i, const char *extra)
{
	char ago[64];

	if (s->seen_s[i] < 0)
		snprintf(ago, sizeof ago, "never connected");
	else
		snprintf(ago, sizeof ago, "last heard %" PRId64 " s ago", s->seen_s[i]);
	if (strcmp(s->state[i], "ok") == 0) {
		printf("%-14s ok%s\n", label, extra);
		return 1;
	}
	if (strcmp(s->state[i], "STALE") == 0)
		printf("%-14s NOT RESPONDING (connected, but %s)\n", label, ago);
	else
		printf("%-14s NOT CONNECTED (%s)\n", label, ago);
	return 0;
}

static int cmd_status(void)
{
	char path[PATH_MAX], buf[2048], extra[64], up[32];
	struct status s = { .seen_s = { -1, -1, -1 }, .pir_rise_s = -1 };
	FILE *f;
	size_t n;
	int64_t age_s;
	int ok = 1, r = snprintf(path, sizeof path, "%s/status", pss_run_dir());

	if (r < 0 || (size_t)r >= sizeof path) {
		fprintf(stderr, "pss: run path too long\n");
		return 1;
	}
	f = fopen(path, "re");
	if (f == NULL) {
		printf("%-14s NOT RUNNING (no status file: %s)\n", "System:", strerror(errno));
		return 1;
	}
	n = fread(buf, 1, sizeof buf - 1, f);
	if (ferror(f)) {
		fprintf(stderr, "pss: %s: read error\n", path);
		fclose(f);
		return 1;
	}
	fclose(f);
	buf[n] = '\0';
	status_parse(buf, &s);

	age_s = (pss_mono_ns() - s.mono_ns) / 1000000000LL;
	if (s.mono_ns <= 0 || age_s > STATUS_STALE_S) {
		printf("%-14s NOT RUNNING (last status %" PRId64 " s old)\n", "System:", age_s);
		return 1;
	}
	fmt_dur(up, sizeof up, s.up_s * 1000000000LL);
	printf("%-14s running (up %s)\n", "System:", up);
	printf("%-14s %s\n", "Arm state:", s.arm[0] ? s.arm : "?");
	if (s.pir_now)
		snprintf(extra, sizeof extra, " (motion now)");
	else if (s.pir_rise_s >= 0)
		snprintf(extra, sizeof extra, " (last motion %" PRId64 " s ago)", s.pir_rise_s);
	else
		snprintf(extra, sizeof extra, " (no motion yet)");
	ok &= status_sensor("Motion (PIR):", &s, 0, extra);
	ok &= status_sensor("Camera:", &s, 1, "");
	ok &= status_sensor("Microphone:", &s, 2, "");
	if (s.event[0] == '\0' || strcmp(s.event, "none") == 0) {
		printf("%-14s none open\n", "Event:");
	} else {
		uint64_t id;
		char kind[16];
		int64_t open_s;

		if (sscanf(s.event, "%" SCNu64 " %15s %" SCNd64, &id, kind, &open_s) == 3)
			printf("%-14s #%" PRIu64 " %s, open %" PRId64 " s\n", "Event:", id, kind, open_s);
		else
			printf("%-14s %s\n", "Event:", s.event);
	}
	return ok ? 0 : 1;
}

int main(int argc, char **argv)
{
	static const struct option opts[] = {
		{ "all", no_argument, NULL, 'a' },
		{ "data", required_argument, NULL, 'd' },
		{ "help", no_argument, NULL, 'h' },
		{ NULL, 0, NULL, 0 },
	};
	struct print_ctx c = { .clips_fd = -1 };
	const char *data = NULL;
	char clips[PATH_MAX];
	int opt, r;

	if (argc == 2 && strcmp(argv[1], "status") == 0)
		return cmd_status();
	if (argc < 2 || strcmp(argv[1], "events") != 0) {
		usage();
		return 2;
	}
	optind = 2;
	while ((opt = getopt_long(argc, argv, "", opts, NULL)) != -1) {
		switch (opt) {
		case 'a': c.all = 1; break;
		case 'd': data = optarg; break;
		default: usage(); return opt == 'h' ? 0 : 2;
		}
	}
	if (data == NULL)
		data = pss_data_dir();

	r = snprintf(clips, sizeof clips, "%s/clips", data);
	if (r < 0 || (size_t)r >= sizeof clips) {
		fprintf(stderr, "pss: data path too long\n");
		return 1;
	}
	c.clips_fd = open(clips, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	if (c.clips_fd < 0)
		fprintf(stderr, "pss: %s: %s (clip status unknown)\n", clips, strerror(errno));

	r = store_scan(data, PSS_LOG_EVENTS, print_visitor, &c);
	if (c.clips_fd >= 0)
		close(c.clips_fd);
	if (r != 0) {
		fprintf(stderr, "pss: could not read the event log in %s\n", data);
		return 1;
	}
	for (size_t i = 0; i < c.n_open; i++) {
		char when[32];

		fmt_wall(when, sizeof when, c.open[i].start_wall_ns);
		printf("%s  %-7s #%-4" PRIu64 " IN PROGRESS\n", when,
		       c.open[i].kind == PSS_EV_ENTRY ? "ENTRY" : "EVENT", c.open[i].event_id);
	}
	if (c.open_overflow > 0)
		printf("(%zu more open events not shown)\n", c.open_overflow);
	if (c.all && store_scan(data, PSS_LOG_STATS, print_visitor, &c) != 0)
		fprintf(stderr, "pss: could not read the stats log in %s\n", data);
	printf("-- %" PRIu64 " events, %" PRIu64 " boots, %" PRIu64 " stats records%s\n",
	       c.events, c.boots, c.stats, c.unknown ? " (some records of unknown type skipped)" : "");
	return 0;
}
