#pragma once

// The PS3Dev GCC 7.2/newlib libstdc++ <cstdio> omits std::snprintf even though
// jsoncpp's public config uses it. Make the existing C declaration visible in
// std for this target only; no upstream jsoncpp file is modified.
#include <stdio.h>
namespace std { using ::snprintf; }
