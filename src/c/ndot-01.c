#include <pebble.h>
#include <ctype.h>
#include <stdlib.h>

// NDOT-01 — a Nothing-inspired Glyph watchface for 144x168 Pebbles.
// Primary target: Pebble 2 Duo (flint, 1-bit black & white).
// The design deliberately uses only black/white. The time mimics Nothing's
// NDot typeface: a tight 5x7 dot grid with large, near-touching dots and no
// unlit-dot noise. The right column quotes the Phone (1)/(2) Glyph back
// panel. Battery is four coarse dots, never an exact percentage.

static Window *s_window;
static Layer *s_canvas;

static bool s_invert = false;     // false: white on black, true: black on white
static bool s_show_steps = true;

// What the 12-zone Glyph strip indicates (chosen in settings).
typedef enum {
  GLYPH_MINUTE = 0,  // progress through the current hour
  GLYPH_DAY = 1,     // progress through today
  GLYPH_WEEK = 2,    // progress through the week (Mon-Sun)
  GLYPH_YEAR = 3,    // progress through the year
  GLYPH_STEPS = 4,   // today's steps toward the step goal
  GLYPH_ACTIVE = 5,  // today's active minutes toward the active goal
  GLYPH_SLEEP = 6,   // sleep in the last 24h toward the sleep goal
} GlyphMode;

static int s_glyph_mode = GLYPH_MINUTE;
static int s_step_goal = 8000;
static int s_active_goal = 30;  // minutes
static int s_sleep_goal = 8;    // hours

#define PERSIST_INVERT 1
#define PERSIST_SHOW_STEPS 2
#define PERSIST_GLYPH_MODE 3
#define PERSIST_STEP_GOAL 4
#define PERSIST_ACTIVE_GOAL 5
#define PERSIST_SLEEP_GOAL 6


static GColor fg(void) { return s_invert ? GColorBlack : GColorWhite; }
static GColor bg(void) { return s_invert ? GColorWhite : GColorBlack; }

static void draw_text(GContext *ctx, const char *text, const char *font_key,
                      GRect box, GTextAlignment align) {
  graphics_context_set_text_color(ctx, fg());
  graphics_draw_text(ctx, text, fonts_get_system_font(font_key), box,
                     GTextOverflowModeTrailingEllipsis, align, NULL);
}

static void draw_screw(GContext *ctx, int x, int y) {
  graphics_context_set_stroke_color(ctx, fg());
  graphics_context_set_stroke_width(ctx, 1);
  graphics_draw_circle(ctx, GPoint(x, y), 3);
  graphics_draw_line(ctx, GPoint(x - 2, y), GPoint(x + 2, y));
}

// --- NDot-style numerals --------------------------------------------------
// Tight 5x7 dot grid in the manner of Nothing's NDot57: large dots with a
// 1px gap, cut corners, and no unlit dots. Each row is a 5-bit mask.

static const uint8_t DIGITS[10][7] = {
  {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E}, // 0
  {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E}, // 1
  {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F}, // 2
  {0x1F, 0x01, 0x02, 0x06, 0x01, 0x11, 0x0E}, // 3
  {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}, // 4
  {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E}, // 5
  {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E}, // 6
  {0x1F, 0x01, 0x02, 0x04, 0x04, 0x04, 0x04}, // 7
  {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}, // 8
  {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C}, // 9
};

static void draw_dot(GContext *ctx, int cx, int cy) {
  // 6px octagonal dot (fill_circle radius 3 would be 7px and touch its
  // neighbours on the 7px pitch).
  graphics_context_set_fill_color(ctx, fg());
  graphics_fill_rect(ctx, GRect(cx - 3, cy - 2, 6, 4), 0, GCornerNone);
  graphics_fill_rect(ctx, GRect(cx - 2, cy - 3, 4, 6), 0, GCornerNone);
}

static void draw_digit(GContext *ctx, int digit, int ox, int oy) {
  for (int row = 0; row < 7; row++) {
    for (int col = 0; col < 5; col++) {
      if ((DIGITS[digit][row] >> (4 - col)) & 1) {
        draw_dot(ctx, ox + col * 7, oy + row * 7);
      }
    }
  }
}

// Rounded light-tube stroke, used for the diagonal essential dash.
static void tube_line(GContext *ctx, GPoint a, GPoint b) {
  graphics_context_set_stroke_color(ctx, fg());
  graphics_context_set_stroke_width(ctx, 5);
  graphics_draw_line(ctx, a, b);
  graphics_context_set_fill_color(ctx, fg());
  graphics_fill_circle(ctx, a, 2);
  graphics_fill_circle(ctx, b, 2);
}

static void draw_battery_dots(GContext *ctx, BatteryChargeState battery,
                              bool quiet_time) {
  // Intentionally coarse: four dots by quartile, never an exact percentage.
  int filled = battery.charge_percent > 75 ? 4 :
               battery.charge_percent > 50 ? 3 :
               battery.charge_percent > 25 ? 2 :
               battery.charge_percent > 10 ? 1 : 0;
  if (battery.is_charging && !quiet_time) {  // QT label takes this space
    draw_text(ctx, "+", FONT_KEY_GOTHIC_14_BOLD,
              GRect(84, 4, 12, 18), GTextAlignmentCenter);
  }
  for (int i = 0; i < 4; i++) {
    GPoint p = GPoint(101 + i * 8, 12);
    if (i < filled) {
      graphics_context_set_fill_color(ctx, fg());
      graphics_fill_circle(ctx, p, 3);
    } else {
      graphics_context_set_stroke_color(ctx, fg());
      graphics_context_set_stroke_width(ctx, 1);
      graphics_draw_circle(ctx, p, 3);
    }
  }
}

static void format_steps(char *buf, size_t size, int steps) {
  if (steps >= 10000) {
    snprintf(buf, size, "%d,%03d", steps / 1000, steps % 1000);
  } else if (steps >= 1000) {
    snprintf(buf, size, "%d,%03d", steps / 1000, steps % 1000);
  } else {
    snprintf(buf, size, "%d", steps);
  }
}

// Progress for the Glyph strip, in permille (0-1000), plus its tiny label.
static int glyph_progress_permille(struct tm *t, time_t now,
                                   const char **label) {
  int day_permille = (t->tm_hour * 60 + t->tm_min) * 1000 / 1440;
  int value = 0;
  switch (s_glyph_mode) {
    case GLYPH_DAY:
      *label = "DAY";
      value = day_permille;
      break;
    case GLYPH_WEEK: {
      *label = "WEEK";
      int weekday = (t->tm_wday + 6) % 7;  // Monday = 0
      value = (weekday * 1000 + day_permille) / 7;
      break;
    }
    case GLYPH_YEAR: {
      *label = "YEAR";
      int year = t->tm_year + 1900;
      bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
      int days = leap ? 366 : 365;
      value = (t->tm_yday * 1000 + day_permille) / days;
      break;
    }
    case GLYPH_STEPS: {
      *label = "STEP";
      int steps = PBL_IF_HEALTH_ELSE(
          (int)health_service_sum_today(HealthMetricStepCount), 0);
      value = s_step_goal > 0 ? steps * 1000 / s_step_goal : 0;
      break;
    }
    case GLYPH_ACTIVE: {
      *label = "ACT";
      int active_min = PBL_IF_HEALTH_ELSE(
          (int)health_service_sum_today(HealthMetricActiveSeconds), 0) / 60;
      value = s_active_goal > 0 ? active_min * 1000 / s_active_goal : 0;
      break;
    }
    case GLYPH_SLEEP: {
      *label = "SLEEP";
      int sleep_sec = PBL_IF_HEALTH_ELSE(
          (int)health_service_sum(HealthMetricSleepSeconds,
                                  now - 24 * 3600, now), 0);
      value = s_sleep_goal > 0 ? sleep_sec * 1000 / (s_sleep_goal * 3600) : 0;
      break;
    }
    case GLYPH_MINUTE:
    default:
      *label = "MIN";
      value = t->tm_min * 1000 / 60;
      break;
  }
  if (value < 0) value = 0;
  if (value > 1000) value = 1000;
  return value;
}

static void canvas_update_proc(Layer *layer, GContext *ctx) {
  GRect bounds = layer_get_bounds(layer);
  (void)bounds;

  time_t now = time(NULL);
  struct tm *t = localtime(&now);
  BatteryChargeState battery = battery_state_service_peek();
  bool connected = connection_service_peek_pebble_app_connection();

  // Ground
  graphics_context_set_fill_color(ctx, bg());
  graphics_fill_rect(ctx, GRect(0, 0, 144, 168), 0, GCornerNone);

  // Transparent-case seam + exposed screws
  graphics_context_set_stroke_color(ctx, fg());
  graphics_context_set_stroke_width(ctx, 1);
  graphics_draw_round_rect(ctx, GRect(3, 3, 138, 162), 8);
  draw_screw(ctx, 10, 10);
  draw_screw(ctx, 133, 10);
  draw_screw(ctx, 10, 157);
  draw_screw(ctx, 133, 157);

  // Header: model plate / connection / battery
  draw_text(ctx, "NDOT-01", FONT_KEY_GOTHIC_14_BOLD,
            GRect(17, 4, 58, 18), GTextAlignmentLeft);

  if (quiet_time_is_active()) {
    draw_text(ctx, "QT", FONT_KEY_GOTHIC_14_BOLD,
              GRect(78, 4, 20, 18), GTextAlignmentCenter);
  }

  draw_battery_dots(ctx, battery, quiet_time_is_active());

  // Hairlines, with a small circuit jog in the top seam
  graphics_context_set_stroke_color(ctx, fg());
  graphics_draw_line(ctx, GPoint(10, 25), GPoint(102, 25));
  graphics_draw_line(ctx, GPoint(102, 25), GPoint(110, 19));
  graphics_draw_line(ctx, GPoint(110, 19), GPoint(134, 19));
  graphics_draw_line(ctx, GPoint(10, 138), GPoint(134, 138));

  // Stacked NDot time: HH over MM
  int hour = t->tm_hour;
  bool is_pm = hour >= 12;
  if (!clock_is_24h_style()) {
    hour %= 12;
    if (hour == 0) hour = 12;
  }
  draw_digit(ctx, hour / 10, 13, 35);
  draw_digit(ctx, hour % 10, 55, 35);
  draw_digit(ctx, t->tm_min / 10, 13, 89);
  draw_digit(ctx, t->tm_min % 10, 55, 89);

  if (!clock_is_24h_style()) {
    draw_text(ctx, is_pm ? "PM" : "AM", FONT_KEY_GOTHIC_14_BOLD,
              GRect(88, 86, 22, 18), GTextAlignmentLeft);
  }

  // Right column quotes the Phone (1)/(2) back panel: the diagonal
  // essential-notification dash on top, a 12-zone segmented strip showing
  // the configured progress, and the exclamation dot below. Completed
  // zones are solid, the current zone fills in proportion, and future
  // zones are hairline dashes.
  if (connected) {
    tube_line(ctx, GPoint(112, 35), GPoint(129, 28));
  } else {  // essential dash unlit: phone not connected
    graphics_context_set_stroke_color(ctx, fg());
    graphics_context_set_stroke_width(ctx, 1);
    graphics_draw_line(ctx, GPoint(112, 35), GPoint(129, 28));
  }
  const char *glyph_label = "MIN";
  int permille = glyph_progress_permille(t, now, &glyph_label);
  draw_text(ctx, glyph_label, FONT_KEY_GOTHIC_09,
            GRect(104, 37, 30, 10), GTextAlignmentCenter);
  int completed = permille * 12 / 1000;
  int partial = (permille * 12 % 1000) * 18 / 1000;  // px within current zone
  for (int i = 0; i < 12; i++) {
    GRect seg = GRect(110, 48 + i * 7, 18, 4);
    if (i < completed) {
      graphics_context_set_fill_color(ctx, fg());
      graphics_fill_rect(ctx, seg, 2, GCornersAll);
    } else if (i == completed && permille < 1000) {
      graphics_context_set_stroke_color(ctx, fg());
      graphics_context_set_stroke_width(ctx, 1);
      graphics_draw_round_rect(ctx, seg, 2);
      if (partial > 0) {
        graphics_context_set_fill_color(ctx, fg());
        graphics_fill_rect(ctx, GRect(110, 48 + i * 7, partial, 4),
                           2, GCornersAll);
      }
    } else {
      graphics_context_set_stroke_color(ctx, fg());
      graphics_context_set_stroke_width(ctx, 1);
      graphics_draw_line(ctx, GPoint(112, 50 + i * 7),
                         GPoint(126, 50 + i * 7));
    }
  }
  // Exclamation dot: solid while charging or when the goal is complete.
  if (battery.is_charging || permille >= 1000) {
    graphics_context_set_fill_color(ctx, fg());
    graphics_fill_circle(ctx, GPoint(119, 133), 2);
  } else {
    graphics_context_set_stroke_color(ctx, fg());
    graphics_context_set_stroke_width(ctx, 1);
    graphics_draw_circle(ctx, GPoint(119, 133), 2);
  }

  // Footer: date / steps (or a quiet technical label if steps are off)
  char date_text[24];
  strftime(date_text, sizeof(date_text), "%a %d %b", t);
  for (char *p = date_text; *p; p++) *p = toupper((unsigned char)*p);
  draw_text(ctx, "DATE", FONT_KEY_GOTHIC_09,
            GRect(17, 139, 40, 10), GTextAlignmentLeft);
  draw_text(ctx, date_text, FONT_KEY_GOTHIC_14,
            GRect(17, 147, 66, 16), GTextAlignmentLeft);

  if (s_show_steps) {
    int steps = PBL_IF_HEALTH_ELSE(
        (int)health_service_sum_today(HealthMetricStepCount), 0);
    char steps_text[20];
    format_steps(steps_text, sizeof(steps_text), steps);
    draw_text(ctx, "STEPS", FONT_KEY_GOTHIC_09,
              GRect(87, 139, 40, 10), GTextAlignmentRight);
    draw_text(ctx, steps_text, FONT_KEY_GOTHIC_14,
              GRect(82, 147, 45, 16), GTextAlignmentRight);
  } else {
    draw_text(ctx, "DISPLAY", FONT_KEY_GOTHIC_09,
              GRect(82, 139, 45, 10), GTextAlignmentRight);
    draw_text(ctx, "144x168", FONT_KEY_GOTHIC_14,
              GRect(82, 147, 45, 16), GTextAlignmentRight);
  }
}

static void mark_dirty(void) {
  if (s_canvas) layer_mark_dirty(s_canvas);
}

static void tick_handler(struct tm *tick_time, TimeUnits units_changed) {
  (void)tick_time;
  (void)units_changed;
  mark_dirty();
}

static void battery_handler(BatteryChargeState state) {
  (void)state;
  mark_dirty();
}

static void connection_handler(bool connected) {
  (void)connected;
  mark_dirty();
}

static void inbox_received_handler(DictionaryIterator *iter, void *context) {
  (void)context;
  Tuple *invert = dict_find(iter, MESSAGE_KEY_Invert);
  if (invert) {
    s_invert = invert->value->int32 != 0;
    persist_write_bool(PERSIST_INVERT, s_invert);
  }
  Tuple *steps = dict_find(iter, MESSAGE_KEY_ShowSteps);
  if (steps) {
    s_show_steps = steps->value->int32 != 0;
    persist_write_bool(PERSIST_SHOW_STEPS, s_show_steps);
  }
  Tuple *mode = dict_find(iter, MESSAGE_KEY_GlyphMode);
  if (mode) {
    s_glyph_mode = mode->type == TUPLE_CSTRING ? atoi(mode->value->cstring)
                                               : mode->value->int32;
    if (s_glyph_mode < GLYPH_MINUTE || s_glyph_mode > GLYPH_SLEEP) {
      s_glyph_mode = GLYPH_MINUTE;
    }
    persist_write_int(PERSIST_GLYPH_MODE, s_glyph_mode);
  }
  Tuple *step_goal = dict_find(iter, MESSAGE_KEY_StepGoal);
  if (step_goal) {
    s_step_goal = step_goal->type == TUPLE_CSTRING
                      ? atoi(step_goal->value->cstring)
                      : step_goal->value->int32;
    persist_write_int(PERSIST_STEP_GOAL, s_step_goal);
  }
  Tuple *active_goal = dict_find(iter, MESSAGE_KEY_ActiveGoal);
  if (active_goal) {
    s_active_goal = active_goal->type == TUPLE_CSTRING
                        ? atoi(active_goal->value->cstring)
                        : active_goal->value->int32;
    persist_write_int(PERSIST_ACTIVE_GOAL, s_active_goal);
  }
  Tuple *sleep_goal = dict_find(iter, MESSAGE_KEY_SleepGoal);
  if (sleep_goal) {
    s_sleep_goal = sleep_goal->type == TUPLE_CSTRING
                       ? atoi(sleep_goal->value->cstring)
                       : sleep_goal->value->int32;
    persist_write_int(PERSIST_SLEEP_GOAL, s_sleep_goal);
  }
  mark_dirty();
}

static void window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  s_canvas = layer_create(layer_get_bounds(root));
  layer_set_update_proc(s_canvas, canvas_update_proc);
  layer_add_child(root, s_canvas);
}

static void window_unload(Window *window) {
  (void)window;
  layer_destroy(s_canvas);
  s_canvas = NULL;
}

static void init(void) {
  if (persist_exists(PERSIST_INVERT)) {
    s_invert = persist_read_bool(PERSIST_INVERT);
  }
  if (persist_exists(PERSIST_SHOW_STEPS)) {
    s_show_steps = persist_read_bool(PERSIST_SHOW_STEPS);
  }
  if (persist_exists(PERSIST_GLYPH_MODE)) {
    s_glyph_mode = persist_read_int(PERSIST_GLYPH_MODE);
  }
  if (persist_exists(PERSIST_STEP_GOAL)) {
    s_step_goal = persist_read_int(PERSIST_STEP_GOAL);
  }
  if (persist_exists(PERSIST_ACTIVE_GOAL)) {
    s_active_goal = persist_read_int(PERSIST_ACTIVE_GOAL);
  }
  if (persist_exists(PERSIST_SLEEP_GOAL)) {
    s_sleep_goal = persist_read_int(PERSIST_SLEEP_GOAL);
  }

  s_window = window_create();
  window_set_background_color(s_window, bg());
  window_set_window_handlers(s_window, (WindowHandlers){
    .load = window_load,
    .unload = window_unload,
  });
  window_stack_push(s_window, true);

  tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
  battery_state_service_subscribe(battery_handler);
  connection_service_subscribe((ConnectionHandlers){
    .pebble_app_connection_handler = connection_handler,
  });

  app_message_register_inbox_received(inbox_received_handler);
  app_message_open(128, 128);
}

static void deinit(void) {
  tick_timer_service_unsubscribe();
  battery_state_service_unsubscribe();
  connection_service_unsubscribe();
  window_destroy(s_window);
}

int main(void) {
  init();
  app_event_loop();
  deinit();
}
