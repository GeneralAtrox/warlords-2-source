/* Standalone far returns in the DOS overlay export table. */
#include "dlane17.h"

/* a7d1:020f. Called before allocating the random map workspace at a7d1:0010. */
void w2d_rmPrepareMap(void)
{
}

/* a716:0ad0. First empty far procedure following river cleanup. */
void w2d_rmRiverEnd(void)
{
}

/* a716:0ad5. Second consecutive empty far procedure following river cleanup. */
void w2d_rmRiverClose(void)
{
}

/* 73a3:1986. Movement call sites include 67c5:13dd and 6c6e:0d86. */
void w2d_finishAiMove(void)
{
}

/* 7c1a:0038. 91a2:267e calls the far procedure with a jump directly to its epilogue. */
void w2d_finishAiRegions(void)
{
}
