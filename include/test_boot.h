#ifndef __TEST_BOOT_H__
#define __TEST_BOOT_H__

// The global include for a headless test boot (adm/dist/test swaps it in for
// <global.h>). The define is in place before the master compiles, so the
// master knows it is a test boot from the start of preload, which flag()
// runs too late to tell it.
#define __TEST_BOOT__ 1

#include <global.h>

#endif // __TEST_BOOT_H__
