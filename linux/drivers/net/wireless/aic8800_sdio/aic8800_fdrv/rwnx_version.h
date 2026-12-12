#ifndef _RWNX_VERSION_H_
#define _RWNX_VERSION_H_

#include "rwnx_version_gen.h"

static inline void rwnx_print_version(void)
{
	AICWFDBG(LOGINFO, RWNX_VERS_BANNER"\n");
	AICWFDBG(LOGINFO, "AIC8800_SDIO driver ver:%s-mm2 \r", RELEASE_DATE);
}

#endif /* _RWNX_VERSION_H_ */
