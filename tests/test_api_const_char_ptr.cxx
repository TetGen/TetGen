#include "tetgen.h"

#include <cstdio>
#include <string>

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
  const char *switches = "pq";
  ok &= check(b.parse_commandline(switches),
              "parse_commandline(const char *)");
  ok &= check(b.plc == 1 && b.quality == 1,
              "parse_commandline(const char *) applies switches");

  tetgenbehavior string_b;
  std::string string_switches("pq");
  ok &= check(string_b.parse_commandline(string_switches.c_str()),
              "parse_commandline(std::string::c_str())");
  ok &= check(string_b.plc == 1 && string_b.quality == 1,
              "parse_commandline(std::string::c_str()) applies switches");

  tetgenbehavior argc_b;
  const char *argv[] = {"tetgen", "-pq", "input.poly", NULL};
  ok &= check(argc_b.parse_commandline(3, argv),
              "parse_commandline(int, const char **)");
  ok &= check(argc_b.plc == 1 && argc_b.quality == 1,
              "parse_commandline(int, const char **) applies switches");

  tetgenio in;
  tetgenio out;
  make_tetrahedron_input(in);
  const char *tet_switches = "Q";
  tetrahedralize(tet_switches, &in, &out);
  ok &= check(out.numberofpoints == 4 && out.numberoftetrahedra >= 1,
              "tetrahedralize(const char *, ...) produces mesh");

  tetgenio string_in;
  tetgenio string_out;
  make_tetrahedron_input(string_in);
  std::string string_tet_switches("Q");
  tetrahedralize(string_tet_switches.c_str(), &string_in, &string_out);
  ok &= check(string_out.numberofpoints == 4 &&
              string_out.numberoftetrahedra >= 1,
              "tetrahedralize(std::string::c_str(), ...) produces mesh");

  return ok ? 0 : 1;
}
