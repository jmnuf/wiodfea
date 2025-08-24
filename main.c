#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <raylib.h>
#include "mujs.h"

#define NOB_IMPLEMENTATION
#include "nob.h"

static inline Color read_color(js_State *J, int idx) {
  js_getproperty(J, idx, "r");
  unsigned char r = js_tointeger(J, idx + 1);
  js_pop(J, 1);
  js_getproperty(J, idx, "g");
  unsigned char g = js_tointeger(J, idx + 1);
  js_pop(J, 1);
  js_getproperty(J, idx, "b");
  unsigned char b = js_tointeger(J, idx + 1);
  js_pop(J, 1);

  unsigned char a = 255;
  if (js_hasproperty(J, idx, "a")) {
    js_getproperty(J, idx, "a");
    a = js_tointeger(J, idx + 1);
    js_pop(J, 1);
  }

  return (Color) { r, g, b, a };
}

static void jsB_eprint(js_State *J) {
  int i, top = js_gettop(J);
  for (i = 1; i < top; ++i) {
    const char *s = js_tostring(J, i);
    if (i == 1) {
      fputs(s, stderr);
      continue;
    }
    fprintf(stderr, " %s", s);
  }
  js_pushundefined(J);
}

static void jsB_eprintn(js_State *J) {
  jsB_eprint(J);
  fputs("\n", stderr);
}

static void jsB_print(js_State *J) {
  int i, top = js_gettop(J);
  for (i = 1; i < top; ++i) {
    const char *s = js_tostring(J, i);
    if (i > 1) putchar(' ');
    fputs(s, stdout);
  }
  js_pushundefined(J);
}

static void jsB_printn(js_State *J) {
  jsB_print(J);
  putchar('\n');
}

static void jsB_Math_clamp(js_State *J) {
  double x = js_tonumber(J, 1);
  double min = js_tonumber(J, 2);
  double max = js_tonumber(J, 3);
  if (x < min) {
    js_pushnumber(J, min);
  } else if (x > max) {
    js_pushnumber(J, max);
  } else {
    js_pushnumber(J, x);
  }
}

static void jsB_Math_floor(js_State *J) {
  double x = js_tonumber(J, 1);
  x = floor(x);
  js_pushnumber(J, x);
}

static void jsB_Math_round(js_State *J) {
  double x = js_tonumber(J, 1);
  x = round(x);
  js_pushnumber(J, x);
}

static void jsB_Math_random(js_State *J) {
  double x = (double)rand() / (double)RAND_MAX;
  js_pushnumber(J, x);
}

static void jsB_background(js_State *J) {
  if (!js_isobject(J, 1)) {
    js_newtypeerror(J, "Background expects a color object with 'r' (red), 'g' (green), 'b' (blue) and optionally an 'a' (alpha) property");
    js_throw(J);
  }
  Color color = read_color(J, 1);
  ClearBackground(color);
  js_pushundefined(J);
}

static void jsB_screen_size(js_State *J) {
  int width = GetScreenWidth();
  int height = GetScreenHeight();

  size_t mark = nob_temp_save();
  const char *str = nob_temp_sprintf("new Vec2(%d, %d);", width, height);
  js_pushstring(J, str);
  js_eval(J);
  nob_temp_rewind(mark);
}

static void jsB_fill_rect(js_State *J) {
  int posX = js_tointeger(J, 1);
  int posY = js_tointeger(J, 2);
  int width = js_tointeger(J, 3);
  int height = js_tointeger(J, 4);

  Color color = {0};
  if (js_isobject(J, 5)) {
    color = read_color(J, 5);
  } else {
    int x = js_tointeger(J, 5);
    color = *((Color*) &x);
  }

  DrawRectangle(posX, posY, width, height, color);
  js_pushundefined(J);
}

static void jsB_outline_rect(js_State *J) {
  int posX = js_tointeger(J, 1);
  int posY = js_tointeger(J, 2);
  int width = js_tointeger(J, 3);
  int height = js_tointeger(J, 4);

  Color color = {0};
  if (js_isobject(J, 5)) {
    color = read_color(J, 5);
  } else {
    int x = js_tointeger(J, 5);
    color = *((Color*) &x);
  }

  DrawRectangleLines(posX, posY, width, height, color);
  js_pushundefined(J);
}


static void setup_js_console(js_State *J) {
  js_newcfunction(J, jsB_print, "print", 0);
  js_setglobal(J, "print");
  js_newcfunction(J, jsB_printn, "printn", 0);
  js_setglobal(J, "printn");

  js_newcfunction(J, jsB_eprint, "eprint", 0);
  js_setglobal(J, "eprint");
  js_newcfunction(J, jsB_eprintn, "eprintn", 0);
  js_setglobal(J, "eprintn");

  js_dostring(J, "var console = { log: printn, error: eprintn, warn: eprintn, };");
}

static void setup_js_Math(js_State *J) {
  js_newcfunction(J, jsB_Math_clamp, "__Math_clamp", 3);
  js_setglobal(J, "__Math_clamp");
  js_newcfunction(J, jsB_Math_floor, "__Math_floor", 1);
  js_setglobal(J, "__Math_floor");
  js_newcfunction(J, jsB_Math_round, "__Math_round", 1);
  js_setglobal(J, "__Math_round");
  js_newcfunction(J, jsB_Math_random, "__Math_random", 0);
  js_setglobal(J, "__Math_random");

  js_dostring(J, "var Math = { clamp: __Math_clamp, floor: __Math_floor, round: __Math_round, random: __Math_random }");
}

static void setup_js_vec2_constructor(js_State *J) {
  js_dostring(J,
    "function Vec2(x, y) {\n"
    "  if (!(this instanceof Vec2)) return new Vec2(x, y);\n"
    "  this.x = x;\n"
    "  this.y = y;\n"
    "}\n"
    "Vec2.prototype.add = function(other) {\n"
    "  return new Vec2(this.x + other.x, this.y + other.y);\n"
    "}\n"
    "Vec2.prototype.mult = function(other) {\n"
    "  if (typeof other === 'number') return new Vec2(this.x * other, this.y * other);"
    "  return new Vec2(this.x * other.x, this.y * other.y);\n"
    "}\n"
    "Vec2.prototype.div = function(other) {\n"
    "  if (typeof other === 'number') return new Vec2(this.x / other, this.y / other);"
    "  return new Vec2(this.x / other.x, this.y / other.y);\n"
    "}\n"
    "Vec2.prototype.toString = function() {\n"
    "  return '(' + this.x + ', ' + this.y + ')';\n"
    "}\n"
  );
}

static void setup_js_rgb_helper(js_State *J) {
  js_dostring(J,
    "function RGB(red, green, blue, alpha) {\n"
    "  red = typeof red == 'number' ? red : 0;\n"
    "  green = typeof green == 'number' ? green : red;\n"
    "  blue = typeof blue == 'number' ? blue : green;\n"
    "  alpha = typeof alpha == 'number' ? alpha : 255;\n"
    "  return ({ r: red, g: green, b: blue, a: alpha });\n"
    "}\n"
  );
}

int main(int argc, char **argv) {
  const char *program = nob_shift(argv, argc);

  if (argc < 1) {
    nob_log(NOB_ERROR, "Provide input file");
    printf("Usage: %s <input-path>", program);
    return 1;
  }

  const char *input_file = nob_shift(argv, argc);
  js_State *J;
  J = js_newstate(NULL, NULL, 0);
  if (!J) {
    nob_log(NOB_ERROR, "Could not initialize MuJS.\n");
    return 1;
  }

  setup_js_console(J);
  setup_js_Math(J);
  setup_js_vec2_constructor(J);
  setup_js_rgb_helper(J);

  js_newcfunction(J, jsB_background, "clear_background", 1);
  js_setglobal(J, "clear_background");

  js_newcfunction(J, jsB_screen_size, "screen_size", 0);
  js_setglobal(J, "screen_size");

  js_newcfunction(J, jsB_fill_rect, "fill_rect", 5);
  js_setglobal(J, "fill_rect");

  js_newcfunction(J, jsB_outline_rect, "outline_rect", 5);
  js_setglobal(J, "outline_rect");

  js_dofile(J, input_file);

  if (js_try(J)) {
    nob_log(NOB_ERROR, "%s", js_tostring(J, -1));
    return 1;
  }

  js_pushstring(J, "init();");
  js_eval(J);

  SetTraceLogLevel(LOG_WARNING);

  {
    int i = 0;
    if (!js_isobject(J, i)) {
      nob_log(NOB_ERROR, "Init function is required to return a valid object with a title property");
      return 1;
    }

    js_getproperty(J, i, "title");
    char *title = strdup(js_tostring(J, i + 1));
    nob_log(NOB_INFO, "Current top after reading title: %d", js_gettop(J));
    js_pop(J, 1);

    int width = 800;
    if (js_hasproperty(J, i, "width")) {
      js_getproperty(J, i, "width");
      width = js_tointeger(J, i + 1);
      js_pop(J, 1);
    }
    js_pop(J, 1);

    int height = 600;
    if (js_hasproperty(J, i, "height")) {
      js_getproperty(J, i, "height");
      height = js_tointeger(J, i + 1);
      js_pop(J, 1);
    }
    js_pop(J, 1);

    nob_log(NOB_INFO, "Window Size: %d x %d", width, height);
    InitWindow(width, height, title);
    free(title);
  }

  js_endtry(J);

  SetTargetFPS(60);

  while (!WindowShouldClose()) {
    BeginDrawing();
    if (js_try(J)) {
      nob_log(NOB_ERROR, "%s", js_tostring(J, -1));
      EndDrawing();
      CloseWindow();
      return 1;
    }

    if (IsKeyPressed(KEY_F5)) {
      js_dofile(J, input_file);
      nob_log(NOB_INFO, "Reloaded input file");
    }

    js_pushstring(J, "draw();");
    js_eval(J);
    js_pop(J, 1);

    float dt = GetFrameTime();
    size_t mark = nob_temp_save();
    js_dostring(J, nob_temp_sprintf("if (typeof update === 'function') update(%f);", dt));
    nob_temp_rewind(mark);

    js_endtry(J);
    EndDrawing();
  }

  CloseWindow();

  return 0;
}

