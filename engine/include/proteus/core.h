#ifndef PROTEUS_CORE_H
#define PROTEUS_CORE_H
#ifdef __cplusplus
extern "C" {
#endif
/** Return the runtime version as a static string. */
const char *proteus_version(void);
/** Return 1 for little endian, 0 for big endian. */
int proteus_is_little_endian(void);
#ifdef __cplusplus
}
#endif
#endif
