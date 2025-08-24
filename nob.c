#define NOB_IMPLEMENTATION
#define NOB_STRIP_PREFIX
#include "nob.h"

#define BUILD_FOLDER "./build"
#define EXTERN_FOLDER "./external"

void usage(const char *program) {
  printf("Usage: %s [run|build]\n", program);
  printf("    run        ---        Execute program after compiling\n", program);
  printf("    build      ---        Force building of program\n", program);
}

int main(int argc, char **argv) {
  NOB_GO_REBUILD_URSELF(argc, argv);

  const char *program_name = shift(argv, argc);
  bool run_requested = false;
  bool build_demanded = false;
  while (argc > 0) {
    const char *arg = shift(argv, argc);
    if (strcmp(arg, "run") == 0) {
      run_requested = true;
      continue;
    }
    if (strcmp(arg, "build") == 0) {
      build_demanded = true;
      continue;
    }
    
    nob_log(ERROR, "Unknown argument provided to build system: %s", arg);
    usage(program_name);
    return 1;
  }

  Cmd cmd = {0};
  if (!mkdir_if_not_exists(BUILD_FOLDER)) return 1;

  const char *output_path;

  output_path = BUILD_FOLDER"/libmujs.o";
  if (build_demanded || needs_rebuild1(output_path, EXTERN_FOLDER"/mujs/one.c")) {
    nob_cc(&cmd);
    cmd_append(&cmd, "-O2");
    nob_cc_output(&cmd, output_path);
    cmd_append(&cmd, "-c");
    nob_cc_inputs(&cmd, EXTERN_FOLDER"/mujs/one.c");
    if (!nob_cmd_run_sync_and_reset(&cmd)) return 1;
  }

  output_path = BUILD_FOLDER"/mujs";
  if (build_demanded || needs_rebuild1(output_path, "./main.c")) {
    nob_cc(&cmd);
    nob_cc_flags(&cmd);
    nob_cc_output(&cmd, output_path);
    nob_cc_inputs(&cmd, "main.c");
    nob_cc_inputs(&cmd, BUILD_FOLDER"/libmujs.o");
    nob_cc_inputs(&cmd, EXTERN_FOLDER"/raylib-5.5_linux_amd64/lib/libraylib.a");
    cmd_append(&cmd, "-I"EXTERN_FOLDER"/raylib-5.5_linux_amd64/include/");
    cmd_append(&cmd, "-I"EXTERN_FOLDER"/mujs/");
    cmd_append(&cmd, "-lm");
    if (!nob_cmd_run_sync_and_reset(&cmd)) return 1;
  }

  if (run_requested) {
    cmd_append(&cmd, output_path);
    cmd_append(&cmd, "squares.js");
    if (!nob_cmd_run_sync_and_reset(&cmd)) return 1;
  }

  return 0;
}
