/* planner.c - the BRAIN of the Distraction-Free Day Planner website (pure C).
 * It is compiled to WebAssembly, so the browser runs this C code.
 * No libraries are used: only simple arrays and loops. */
#define EXPORT(n) __attribute__((export_name(n)))

static char inbuf[1024];      /* JS writes the tasks here (one per line) */
static char outbuf[8192];     /* C writes the finished plan here         */
static int  olen;

/* The 8 distractions: name + rescue tip. Add a new one = add one line. */
static const char *DNAME[8] = {"Phone notifications","Social media scrolling","Gaming",
  "YouTube / Netflix","Friends' chats and calls","Random laptop browsing",
  "Procrastination","Messy or noisy place"};
static const char *DTIP[8] = {
  "Turn on Do Not Disturb and put the phone in another room.",
  "Log out of the apps. Use them only in your planned fun time.",
  "Close the game fully. Play only in your planned fun time.",
  "Close the tab. Never press 'next episode' during work hours.",
  "Tell friends your work hours. Reply only in your planned slot.",
  "Close all tabs except one. Use a full-screen window.",
  "Use the 5-minute rule: open the task and work just 5 minutes.",
  "Clear your desk, wear headphones or move to a quiet corner."};

/* ---- tiny text helpers (we have no string library here) ---- */
static void cat(char *d, const char *s) {
  int n = 0, i = 0; while (d[n]) n++;
  while (s[i] && n < 190) d[n++] = s[i++];
  d[n] = 0;
}
static void copy(char *d, const char *s) { d[0] = 0; cat(d, s); }
static void put(const char *s) { while (*s && olen < 8100) outbuf[olen++] = *s++; outbuf[olen] = 0; }
static void putnum(int n) { char c[3] = {'0' + n / 10, '0' + n % 10, 0}; put(c); }

/* ---- the plan: one slot for every hour of the day ---- */
static char kind[24], buf[24][200];
static const char *task[4];
static int cur, wakeH, lastH;

static void add(char k, const char *t) {      /* fill current hour, move on */
  if (cur >= wakeH && cur < lastH) { kind[cur] = k; copy(buf[cur], t); }
  cur++;
}
static void setHour(int h, char k, const char *t) { kind[h] = k; copy(buf[h], t); }

/* dm = distractions chosen (bit i = distraction i), am = activities (1 yoga, 2 meditation, 4 sports) */
EXPORT("build_plan")
int build_plan(int wake, int sleepH, int work, int dm, int am) {
  char text[200]; char *p = inbuf; int nt = 0, worked = 0, h, i;
  int fun = dm & (2 | 4 | 8 | 16);            /* entertainment distractions */

  while (*p && nt < 4) {                       /* read the tasks */
    task[nt++] = p;
    while (*p && *p != '\n') p++;
    if (*p == '\n') *p++ = 0;
  }
  if (nt == 0) task[nt++] = "your main goal";

  for (i = 0; i < 24; i++) { kind[i] = 0; buf[i][0] = 0; }
  wakeH = wake; cur = wake;
  lastH = sleepH - 3 - (fun ? 1 : 0);          /* keep the evening + fun time safe */

  /* Morning routine */
  add('h', (dm & 1) ? "Wake up, drink water. Phone stays on Do Not Disturb"
                    : "Wake up, drink water. No phone for the first hour");
  if (am & 1) add('h', "Yoga: stretching and deep breathing");
  if (am & 2) add('h', "Meditation: 15 minutes of silence, then read today's tasks");
  if (am & 4) add('h', "Sports: running, cycling, badminton or gym");

  copy(text, "Breakfast and read this plan");
  if (dm & 128) cat(text, " + clean desk, wear headphones");
  if (dm & 64)  cat(text, " + 5-minute start rule: open task 1 now");
  add('m', text);

  /* Work blocks: hardest task first, when the mind is fresh */
  while (cur < 13 && worked < work) {
    copy(text, "Deep work: "); cat(text, task[worked % nt]);
    if (dm & 32) cat(text, " [one tab only]");
    if (dm & 31) cat(text, " [phone in another room]");
    add('w', text); worked++;
    if (worked % 2 == 0 && cur < 13 && worked < work) add('b', "Short break: walk, water, stretch (no screens)");
  }
  if (cur < 13) cur = 13;
  add('m', "Lunch and a 15 minute walk");
  while (worked < work && cur < lastH) {
    copy(text, "Deep work: "); cat(text, task[worked % nt]);
    if (dm & 32) cat(text, " [one tab only]");
    if (dm & 31) cat(text, " [phone in another room]");
    add('w', text); worked++;
    if (worked % 2 == 0 && worked < work) add('b', "Short break: walk, water, stretch (no screens)");
  }
  add('h', "Evening walk, hobby, music or cooking");

  /* Protected fun time: fun is planned, not banned */
  if (fun) {
    int first = 1;
    copy(text, "Planned fun time (30-45 min, timer ON): ");
    for (i = 1; i <= 4; i++) if (dm & (1 << i)) { if (!first) cat(text, " + "); cat(text, DNAME[i]); first = 0; }
    setHour(sleepH - 4, 'f', text);
  }
  /* Fixed evening routine */
  setHour(sleepH - 3, 'e', "Dinner with family (no screens)");
  setHour(sleepH - 2, 'e', "Journal: what did I finish today? Plan tomorrow");
  setHour(sleepH - 1, 'e', "Wind down: phone OFF, read a book");

  /* Write the plan as lines:  hour|kind|text */
  olen = 0; outbuf[0] = 0;
  for (h = wake; h < sleepH; h++) {
    putnum(h); put("|");
    if (kind[h]) { char k[2] = {kind[h], 0}; put(k); put("|"); put(buf[h]); }
    else put("r|Free time: read, rest or hobby");
    put("\n");
  }
  return olen;
}

EXPORT("input_buf")  char *input_buf(void)  { return inbuf; }
EXPORT("output_buf") char *output_buf(void) { return outbuf; }
EXPORT("dist_name")  const char *dist_name(int i) { return DNAME[i]; }
EXPORT("dist_tip")   const char *dist_tip(int i)  { return DTIP[i]; }

/* The coach's message for the report */
EXPORT("verdict")
const char *verdict(int focusMin, int hits) {
  if (hits == 0 && focusMin == 0) return "Start your first focus sprint. Small steps win.";
  if (hits == 0) return "No distractions logged. Excellent discipline!";
  if (focusMin >= hits * 15) return "You slip, but you recover fast. That is real strength.";
  return "Many slips today. Try shorter sprints and keep the phone out of the room.";
}
