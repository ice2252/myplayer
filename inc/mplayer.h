#ifndef __MPLAYER_H__
#define __MPLAYER_H__
#include "circle_bilinklist.h"

int mplayer_start(const char *filename);
void *judge_mplayer_automatic_end(void *arg);
void mplayer_test();

#endif