#include "tetgen.h"

#include <cstdio>

static bool check(bool condition, const char *message)
{
  if (!condition) {
    std::fprintf(stderr, "FAIL: %s\n", message);
    return false;
  }
  return true;
}

static void make_tetrahedron_input(tetgenio &in)
{
  static const REAL points[12] = {
    0.0, 0.0, 0.0,
    1.0, 0.0, 0.0,
    0.0, 1.0, 0.0,
    0.0, 0.0, 1.0
  };

  in.numberofpoints = 4;
  in.pointlist = new REAL[12];
  for (int i = 0; i < 12; ++i) {
    in.pointlist[i] = points[i];
  }
}

int main()
{
  bool ok = true;

  tetgenbehavior b;
  char switches[] = "pq";
  ok &= check(b.parse_commandline(switches),
              "parse_commandline(char *)");
  ok &= check(b.plc == 1 && b.quality == 1,
              "parse_commandline(char *) applies switches");

  tetgenbehavior argc_b;
  char program[] = "tetgen";
  char flag[] = "-pq";
  char input_file[] = "input.poly";
  char *argv[] = {program, flag, input_file, NULL};
  ok &= check(argc_b.parse_commandline(3, argv),
              "parse_commandline(int, char **)");
  ok &= check(argc_b.plc == 1 && argc_b.quality == 1,
              "parse_commandline(int, char **) applies switches");

  tetgenio in;
  tetgenio out;
  make_tetrahedron_input(in);
  char tet_switches[] = "Q";
  tetrahedralize(tet_switches, &in, &out);
  ok &= check(out.numberofpoints == 4 && out.numberoftetrahedra >= 1,
              "tetrahedralize(char *, ...) produces mesh");

  return ok ? 0 : 1;
}
