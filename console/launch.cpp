// Copyright (c) 2026 Mikołaj Mikołajczyk
// SPDX-License-Identifier: MIT
//
// What a desktop's shell does for OpenGothic: it names the game's folder on the command line. A title starts with
// no arguments and no working directory, so this runs before the game's own main(), which is upstream's. The link
// sends main here with --wrap=main.
//
// OPENGOTHIC_ARGS in /data/orbis-env.txt adds arguments, separated by spaces. On the PlayStation 5 they are in
// opengothic-args.txt in the title's folder.
#include <cstdarg>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include <orbis_data.h>
#include <orbis_env.h>
#include <orbis_log.h>

#include "orbis_paths.h"
#include "pad.h"

extern "C" int __real_main(int argc, const char** argv);

static void logLine(const char* fmt, va_list ap) {
  vprintf(fmt,ap);
  printf("\n");
  fflush(stdout);
  }

// The game's own settings go over those in the game data, so the controller's keys are written only once.
static void writePadKeys() {
  std::ifstream     in("Gothic.ini");
  std::stringstream text;
  text << in.rdbuf();
  if(text.str().find("[KEYS]")!=std::string::npos)
    return;
  std::ofstream("Gothic.ini",std::ios::app) << "\n" << Pad::iniKeys;
  }

extern "C" int __wrap_main(int argc, const char** argv) {
  orbis_set_log(logLine);
  // The game writes its saves, its settings and log.txt with relative paths. On the PlayStation 4 those go to the
  // title's own folder under /data. A PlayStation 5 title is a folder that its program can write to; see doc-29.
#if defined(__PROSPERO__)
  orbis_set_anchor_root("/app0/OpenGothic/");
#endif

  writePadKeys();
  Pad::start();

  orbis::DataSearch search;
  search.names   = {"OpenGothic","opengothic","Gothic2","gothic2","GothicII","Gothic II",""};
  search.markers = {{"Data","data","DATA"},{"_work","_Work","_WORK"}};
  const orbis::DataRoot root = orbis::find_data_root(search);

  std::vector<std::string> args = {argc>0 && argv[0]!=nullptr ? argv[0] : "opengothic"};
  if(root.found) {
    args.push_back("-g");
    args.push_back(root.path);
    }
  if(const char* extra = orbis_env_get("OPENGOTHIC_ARGS")) {
    std::istringstream words(extra);
    for(std::string w; words>>w;)
      args.push_back(w);
    }
#if defined(__PROSPERO__)
  // A PlayStation 5 title does not see /data.
  std::ifstream file("/app0/opengothic-args.txt");
  for(std::string w; file>>w;)
    args.push_back(w);
#endif

  std::vector<const char*> list;
  for(const std::string& a:args) {
    orbis_log("argument: %s",a.c_str());
    list.push_back(a.c_str());
    }
  list.push_back(nullptr);
  const int rc = __real_main(int(args.size()),list.data());
  orbis_log("the game returned %d",rc);
  return rc;
  }
