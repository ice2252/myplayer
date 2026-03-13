#include <stdio.h>
#include <dirent.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include "directory.h"

/*
    recursion_dir:递归获取指定目录下所有满足为.mp4及.avi结尾的文件
    @path:要获取的目录名
    @head:链表的头结点的地址
    返回值：
        void
    ./vedeo 
        1.mp4  2.avi  ./test
                         2.mp4   4.avi
    ./vedeo/1.mp4
    ./vedeo/2.avi
    ./vedio/test/2.mp4
    ./vedio/test/4.avi
    ....
*/
void recursion_dir(const char *path, Bilinklist *head)
{
    //1.打开目录
    DIR *drip = opendir(path);
    if(drip == NULL)
    {
        perror("opendir FT fail");
        return ;
    }

    struct stat statbuf;
    char newpath[1024] = {0};

    //2.读取目录中的目录项
    while(1)
    {
        struct dirent* dt = readdir(drip);
        if(dt == NULL)
        {
            break;
        }

        sprintf(newpath, "%s/%s", path, dt->d_name); // ./vedio/1.mp4
        stat(newpath, &statbuf);
        if(S_ISDIR(statbuf.st_mode)) //判断是否为目录
        {
            if(strcmp(dt->d_name, ".") == 0 || strcmp(dt->d_name, "..") == 0)
            {
                continue;
            }
            recursion_dir(newpath, head);
        }   
        if(S_ISREG(statbuf.st_mode)) //是一个普通文件 1.mp4
        {
            if((strcmp(dt->d_name+strlen(dt->d_name)-4, ".avi") == 0) ||  
                (strcmp(dt->d_name+strlen(dt->d_name)-4, ".mp4") == 0))
            {
                tail_insert(head, newpath);
            }
        }
    }

    //3.关闭目录
    closedir(drip);
}