#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <getopt.h>
#include <unistd.h>
#include <signal.h>

#define VERSION "0.9.0"

static volatile int running = 1;
static int use_color = 1;

static void handle_signal(int sig) {
	(void)sig;
	running = 0;
}

#define CLR_RESET "\033[0m"
#define CLR_HEAD  "\033[33m"
#define CLR_FACE  "\033[36m"
#define CLR_BODY  "\033[37m"
#define CLR_FEET  "\033[35m"

struct character {
	const char *name;
	const char *heads[8];
	const char *faces[8];
	const char *body;
	const char *waist;
	const char *feet;
};

static const struct character chars[] = {
	{
		"default",
		{ "   ___", "    ___", "     ___", "      ___",
		  "      ___", "     ___", "    ___", "   ___" },
		{ "  (o o)", "   (o o)", "    (o o)", "     (o o)",
		  "     (o o)", "    (o o)", "   (o o)", "  (o o)" },
		"  /| |\\", "   | |", "  _d b_"
	},
	{
		"cat",
		{ "  /\\_/\\", "   /\\_/\\", "    /\\_/\\", "     /\\_/\\",
		  "     /\\_/\\", "    /\\_/\\", "   /\\_/\\", "  /\\_/\\" },
		{ "  (=^.^=)", "   (=^.^=)", "    (=^.^=)", "     (=^.^=)",
		  "     (=^.^=)", "    (=^.^=)", "   (=^.^=)", "  (=^.^=)" },
		"   (\")_(\")", "    | |", "   _d b_"
	},
	{
		"dog",
		{ "  __  __", "   __  __", "    __  __", "     __  __",
		  "     __  __", "    __  __", "   __  __", "  __  __" },
		{ "  (o  o)", "   (o  o)", "    (o  o)", "     (o  o)",
		  "     (o  o)", "    (o  o)", "   (o  o)", "  (o  o)" },
		"   / UU \\", "   | || |", "   _d  b_"
	},
	{
		"owl",
		{ "  {o,o}", "   {o,o}", "    {o,o}", "     {o,o}",
		  "     {o,o}", "    {o,o}", "   {o,o}", "  {o,o}" },
		{ "  /)_) ", "   /)_) ", "    /)_) ", "     /)_) ",
		  "     /)_) ", "    /)_) ", "   /)_) ", "  /)_) " },
		"   \" \"", "   | |", "  _d b_"
	},
	{
		"frog",
		{ "  @..@", "   @..@", "    @..@", "     @..@",
		  "     @..@", "    @..@", "   @..@", "  @..@" },
		{ "  (---)", "   (---)", "    (---)", "     (---)",
		  "     (---)", "    (---)", "   (---)", "  (---)" },
		"  ( > <)", "   | |", "  _d b_"
	},
};

#define NCHARS (sizeof(chars) / sizeof(chars[0]))
#define NFRAMES 8
#define FRAME_HEIGHT 5

static char frames_color[NFRAMES][256];
static char frames_plain[NFRAMES][256];

static void build_frames(const struct character *ch) {
	for (int i = 0; i < NFRAMES; i++) {
		snprintf(frames_plain[i], sizeof(frames_plain[i]),
			"%s\n%s\n%s\n%s\n%s\n",
			ch->heads[i], ch->faces[i],
			ch->body, ch->waist, ch->feet);
		snprintf(frames_color[i], sizeof(frames_color[i]),
			"%s%s%s\n%s%s%s\n%s%s%s\n%s%s%s\n%s%s%s\n",
			CLR_HEAD, ch->heads[i], CLR_RESET,
			CLR_FACE, ch->faces[i], CLR_RESET,
			CLR_BODY, ch->body, CLR_RESET,
			CLR_BODY, ch->waist, CLR_RESET,
			CLR_FEET, ch->feet, CLR_RESET);
	}
}

static const struct character *find_char(const char *name) {
	for (size_t i = 0; i < NCHARS; i++) {
		if (strcmp(chars[i].name, name) == 0)
			return &chars[i];
	}
	return NULL;
}

static void list_chars(void) {
	printf("available characters:\n");
	for (size_t i = 0; i < NCHARS; i++)
		printf("  %s\n", chars[i].name);
}

static void usage(void) {
	printf("usage: cbobble [-s speed_ms] [-n loops] [-t type] [-r] [-l] [-c] [-v] [-h]\n\n");
	printf("  -s MS    frame delay in milliseconds (default: 150)\n");
	printf("  -n N     number of bobble cycles (default: infinite)\n");
	printf("  -t TYPE  character type (default: default)\n");
	printf("  -r       pick a random character\n");
	printf("  -l       list available characters\n");
	printf("  -c       disable color output\n");
	printf("  -v       print version\n");
	printf("  -h       show this help\n");
}

int main(int argc, char **argv) {
	int delay_ms = 150;
	int loops = 0;
	const char *char_name = "default";
	int random_char = 0;
	int opt;

	while ((opt = getopt(argc, argv, "s:n:t:rlcvh")) != -1) {
		switch (opt) {
		case 's':
			delay_ms = atoi(optarg);
			break;
		case 'n':
			loops = atoi(optarg);
			break;
		case 't':
			char_name = optarg;
			break;
		case 'r':
			random_char = 1;
			break;
		case 'l':
			list_chars();
			return 0;
		case 'c':
			use_color = 0;
			break;
		case 'v':
			printf("cbobble %s\n", VERSION);
			return 0;
		case 'h':
			usage();
			return 0;
		default:
			usage();
			return 1;
		}
	}

	const struct character *ch;
	if (random_char) {
		srand(time(NULL));
		ch = &chars[rand() % NCHARS];
	} else {
		ch = find_char(char_name);
		if (!ch) {
			fprintf(stderr, "unknown character: %s\n", char_name);
			list_chars();
			return 1;
		}
	}

	if (!isatty(STDOUT_FILENO))
		use_color = 0;

	if (delay_ms < 50)
		delay_ms = 50;

	signal(SIGINT, handle_signal);
	signal(SIGTERM, handle_signal);

	build_frames(ch);

	printf("\033[?25l");

	int frame = 0;
	int cycles = 0;
	printf("\n\n\n\n\n");
	while (running) {
		printf("\033[%dA", FRAME_HEIGHT);
		if (use_color)
			printf("%s", frames_color[frame]);
		else
			printf("%s", frames_plain[frame]);
		fflush(stdout);
		frame = (frame + 1) % NFRAMES;
		if (frame == 0 && loops > 0 && ++cycles >= loops)
			break;
		usleep(delay_ms * 1000);
	}

	printf("\033[?25h\n");
	return 0;
}
/* 10 applied 2026-06-17 */
/* 11 applied 2026-06-18 */
/* 12 applied 2026-06-19 */
/* 2026-06-20 */
/* pair 2026-06-20 */
/* 2026-06-21 */
/* pair 2026-06-21 */
/* 2026-06-22 */
/* pair 2026-06-22 */
/* 2026-06-23 */
/* pair 2026-06-23 */
/* 2026-06-24 */
/* pair 2026-06-24 */
/* 2026-06-25 */
/* pair 2026-06-25 */
/* 2026-06-26 */
/* pair 2026-06-26 */
/* 2026-06-27 */
/* pair 2026-06-27 */
/* 2026-06-28 */
/* pair 2026-06-28 */
/* 2026-06-29 */
/* pair 2026-06-29 */
/* 2026-06-30 */
/* pair 2026-06-30 */
/* 2026-07-01 */
/* pair 2026-07-01 */
/* 2026-07-02 */
/* pair 2026-07-02 */
/* 2026-07-03 */
/* pair 2026-07-03 */
/* 2026-07-04 */
/* pair 2026-07-04 */
/* 2026-07-05 */
/* pair 2026-07-05 */
/* 2026-07-06 */
/* pair 2026-07-06 */
/* 2026-07-07 */
/* pair 2026-07-07 */
/* 2026-07-08 */
/* pair 2026-07-08 */
/* 2026-07-09 */
/* pair 2026-07-09 */
/* 2026-07-10 */
/* pair 2026-07-10 */
/* 2026-07-11 */
/* pair 2026-07-11 */
/* 2026-07-12 */
/* pair 2026-07-12 */
/* 2026-07-13 */
/* pair 2026-07-13 */
/* 2026-07-14 */
/* pair 2026-07-14 */
/* 2026-07-15 */
/* pair 2026-07-15 */
/* 2026-07-16 */
/* pair 2026-07-16 */
/* 2026-07-17 */
/* pair 2026-07-17 */
/* 2026-07-18 */
/* pair 2026-07-18 */
/* 2026-07-19 */
/* pair 2026-07-19 */
/* 2026-07-20 */
/* pair 2026-07-20 */
/* 2026-07-21 */
/* pair 2026-07-21 */
/* 2026-07-22 */
/* pair 2026-07-22 */
/* 2026-07-23 */
/* pair 2026-07-23 */
/* 2026-07-24 */
/* pair 2026-07-24 */
/* 2026-07-25 */
/* pair 2026-07-25 */
/* 2026-07-26 */
/* pair 2026-07-26 */
/* 2026-07-27 */
/* pair 2026-07-27 */
/* 2026-07-28 */
/* pair 2026-07-28 */
/* 2026-07-29 */
/* pair 2026-07-29 */
/* 2026-07-30 */
/* pair 2026-07-30 */
/* 2026-07-31 */
/* pair 2026-07-31 */
/* 2026-08-01 */
/* pair 2026-08-01 */
/* 2026-08-02 */
/* pair 2026-08-02 */
/* 2026-08-03 */
/* pair 2026-08-03 */
/* 2026-08-04 */
/* pair 2026-08-04 */
/* 2026-08-05 */
/* pair 2026-08-05 */
/* 2026-08-06 */
/* pair 2026-08-06 */
/* 2026-08-07 */
/* pair 2026-08-07 */
/* 2026-08-08 */
/* pair 2026-08-08 */
/* 2026-08-09 */
/* pair 2026-08-09 */
/* 2026-08-10 */
/* pair 2026-08-10 */
/* 2026-08-11 */
/* pair 2026-08-11 */
/* 2026-08-12 */
/* pair 2026-08-12 */
/* 2026-08-13 */
/* pair 2026-08-13 */
/* 2026-08-14 */
/* pair 2026-08-14 */
/* 2026-08-15 */
/* pair 2026-08-15 */
/* 2026-08-16 */
/* pair 2026-08-16 */
/* 2026-08-17 */
/* pair 2026-08-17 */
/* 2026-08-23 */
/* pair 2026-08-23 */
/* 2026-08-24 */
/* pair 2026-08-24 */
/* 2026-08-25 */
/* pair 2026-08-25 */
/* 2026-08-26 */
/* pair 2026-08-26 */
/* 2026-08-27 */
/* pair 2026-08-27 */
/* 2026-08-28 */
/* pair 2026-08-28 */
/* 2026-08-29 */
/* pair 2026-08-29 */
/* 2026-08-30 */
/* pair 2026-08-30 */
/* 2026-08-31 */
/* pair 2026-08-31 */
/* 2026-09-02 */
/* pair 2026-09-02 */
/* 2026-09-03 */
/* pair 2026-09-03 */
/* 2026-09-04 */
/* pair 2026-09-04 */
/* 2026-09-05 */
/* pair 2026-09-05 */
/* 2026-09-06 */
/* pair 2026-09-06 */
/* 2026-09-07 */
/* pair 2026-09-07 */
/* 2026-09-08 */
/* pair 2026-09-08 */
/* 2026-09-09 */
/* pair 2026-09-09 */
/* 2026-09-10 */
/* pair 2026-09-10 */
/* 2026-09-11 */
/* pair 2026-09-11 */
/* 2026-09-12 */
/* pair 2026-09-12 */
/* 2026-09-13 */
/* pair 2026-09-13 */
/* 2026-09-14 */
/* pair 2026-09-14 */
/* 2026-09-29 */
/* pair 2026-09-29 */
/* 2026-09-30 */
/* pair 2026-09-30 */
/* 2026-10-01 */
/* pair 2026-10-01 */
/* 2026-10-02 */
/* pair 2026-10-02 */
/* 2026-10-03 */
/* pair 2026-10-03 */
/* 2026-10-04 */
/* pair 2026-10-04 */
/* 2026-10-05 */
/* pair 2026-10-05 */
/* 2026-10-06 */
/* pair 2026-10-06 */
/* 2026-10-07 */
/* pair 2026-10-07 */
/* 2026-10-08 */
/* pair 2026-10-08 */
/* 2026-10-09 */
/* pair 2026-10-09 */
/* 2026-10-10 */
/* pair 2026-10-10 */
/* 2026-10-11 */
/* pair 2026-10-11 */
/* 2026-10-12 */
/* pair 2026-10-12 */
/* 2026-10-13 */
/* pair 2026-10-13 */
/* 2026-10-14 */
/* pair 2026-10-14 */
/* 2026-10-15 */
/* pair 2026-10-15 */
/* 2026-10-16 */
/* pair 2026-10-16 */
/* 2026-10-17 */
/* pair 2026-10-17 */
/* 2026-10-18 */
/* pair 2026-10-18 */
/* 2026-10-19 */
/* pair 2026-10-19 */
/* 2026-10-20 */
/* pair 2026-10-20 */
/* 2026-10-21 */
/* pair 2026-10-21 */
/* 2026-10-22 */
/* pair 2026-10-22 */
/* 2026-10-23 */
/* pair 2026-10-23 */
/* 2026-10-24 */
/* pair 2026-10-24 */
/* 2026-10-25 */
/* pair 2026-10-25 */
/* 2026-10-26 */
/* pair 2026-10-26 */
/* 2026-10-27 */
/* pair 2026-10-27 */
/* 2026-10-28 */
/* pair 2026-10-28 */
/* 2026-10-29 */
/* pair 2026-10-29 */
/* 2026-10-30 */
/* pair 2026-10-30 */
/* 2026-10-31 */
/* pair 2026-10-31 */
/* 2026-11-01 */
/* pair 2026-11-01 */
/* 2026-11-02 */
/* pair 2026-11-02 */
/* 2026-11-03 */
/* pair 2026-11-03 */
/* 2026-11-04 */
/* pair 2026-11-04 */
/* 2026-11-05 */
/* pair 2026-11-05 */
/* 2026-11-06 */
/* pair 2026-11-06 */
/* 2026-11-07 */
/* pair 2026-11-07 */
/* 2026-11-08 */
/* pair 2026-11-08 */
/* 2026-11-09 */
/* pair 2026-11-09 */
/* 2026-11-10 */
/* pair 2026-11-10 */
/* 2026-11-11 */
/* pair 2026-11-11 */
/* 2026-11-14 */
/* pair 2026-11-14 */
/* 2026-11-15 */
/* pair 2026-11-15 */
/* 2026-11-16 */
/* pair 2026-11-16 */
/* 2026-11-17 */
/* pair 2026-11-17 */
/* 2026-11-18 */
/* pair 2026-11-18 */
/* 2026-11-19 */
/* pair 2026-11-19 */
/* 2026-11-20 */
/* pair 2026-11-20 */
/* 2026-11-21 */
/* pair 2026-11-21 */
/* 2026-11-22 */
/* pair 2026-11-22 */
/* 2026-11-23 */
/* pair 2026-11-23 */
/* 2026-11-24 */
/* pair 2026-11-24 */
/* 2026-11-25 */
/* pair 2026-11-25 */
/* 2026-11-26 */
/* pair 2026-11-26 */
/* 2026-11-27 */
/* pair 2026-11-27 */
/* 2026-11-28 */
/* pair 2026-11-28 */
/* 2026-11-29 */
/* pair 2026-11-29 */
/* 2026-11-30 */
/* pair 2026-11-30 */
/* 2026-12-01 */
/* pair 2026-12-01 */
/* 2026-12-02 */
/* pair 2026-12-02 */
/* 2026-12-03 */
/* pair 2026-12-03 */
/* 2026-12-04 */
/* pair 2026-12-04 */
/* 2026-12-05 */
/* pair 2026-12-05 */
/* 2026-12-06 */
/* pair 2026-12-06 */
/* 2026-12-07 */
/* pair 2026-12-07 */
/* 2026-12-08 */
/* pair 2026-12-08 */
/* 2026-12-09 */
/* pair 2026-12-09 */
/* 2026-12-10 */
/* pair 2026-12-10 */
/* 2026-12-11 */
/* pair 2026-12-11 */
/* 2026-12-12 */
/* pair 2026-12-12 */
/* 2026-12-13 */
/* pair 2026-12-13 */
/* 2026-12-14 */
/* pair 2026-12-14 */
/* 2026-12-15 */
/* pair 2026-12-15 */
/* 2026-12-16 */
/* pair 2026-12-16 */
/* 2026-12-17 */
/* pair 2026-12-17 */
/* 2026-12-18 */
/* 2026-12-19 */
/* pair 2026-12-19 */
/* 2026-12-20 */
/* pair 2026-12-20 */
/* 2026-12-21 */
/* pair 2026-12-21 */
/* 2026-12-23 */
/* pair 2026-12-23 */
/* 2026-12-24 */
/* pair 2026-12-24 */
/* 2026-12-25 */
/* pair 2026-12-25 */
/* 2026-12-26 */
/* pair 2026-12-26 */
/* 2026-12-27 */
/* pair 2026-12-27 */
/* 2026-12-28 */
/* pair 2026-12-28 */
/* 2026-12-29 */
/* pair 2026-12-29 */
/* 2026-12-30 */
/* pair 2026-12-30 */
/* 2026-12-31 */
/* pair 2026-12-31 */
/* 2027-01-01 */
/* pair 2027-01-01 */
/* 2027-01-02 */
/* pair 2027-01-02 */
