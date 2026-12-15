#pragma once

// PS3Dev GCC 7.2/newlib's libstdc++ <cstdio> omits std::snprintf even though
// JsonCpp 1.9.6 expects it. This target-local include supplies the C declaration
// without patching the pinned upstream sources.
#include <stdio.h>
namespace std { using ::snprintf; }
