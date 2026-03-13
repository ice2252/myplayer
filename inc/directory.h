#ifndef __DIRECTORY_H__
#define __DIRECTORY_H__
#include "circle_bilinklist.h"

/*
    recursion_dir:打印path指定目录下的所有普通文件的路径名
    @path:需要打印的path
    返回值：
        void
*/
void recursion_dir(const char *path, Bilinklist *head);


#endif