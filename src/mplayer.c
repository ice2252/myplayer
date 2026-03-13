#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>
#include <signal.h>
#include <unistd.h>
#include <sys/wait.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <pthread.h>
#include "../LVGL/lvgl.h"
#include "circle_bilinklist.h"
#include "directory.h"
#include "mplayer.h"

#define BLUE_COLOR lv_color_hex(0x33FFFF)

extern lv_font_t my_font_36;

int mplayer_stdin_fd = -1;
int mplayer_pid = -1; //保存每次新fork的播放视频的子进程的ID号
Binode *mplayer_current = NULL; //指向每次要播放的视频的路径节点
pthread_t jud_auto_end; //保存创建的判断自动结束的线程的线程ID
lv_obj_t *mplayer_screen; //保存mplayer的UI的屏幕界面

/*
    mplayer_start：创建子进程来执行mplayer播放视频
    @filename: 待播放的视频
*/
int mplayer_start(const char *filename) 
{
    //1.每次新创建无名管道用于父进程给子进程发送控制指令
    //无名管道只要所有读写端关闭，管道会被内核回收
    int pipefd[2]; //pipefd[0] 读  pipefd[1]写
    if (pipe(pipefd) < 0) return -1;

    //2.创建父子进程
    pid_t pid = fork();
    if (pid == 0) //子进程
    {
        close(pipefd[1]); //子进程关闭管道的写端，由父进程往管道写入控制指令
        dup2(pipefd[0], STDIN_FILENO); //重定向标准输入到管道读端，也就是mplayer从管道读端获取控制指令
        execlp("mplayer64", "mplayer64", "-slave", "-quiet", "-vo", "fbdev2", "-ao", "alsa", 
                       "-geometry","0:0","-zoom","-x","1024","-y","500", filename, NULL); //指定一个外部的mplayer程序
        close(pipefd[0]); //当前子进程mplayer播放结束，把当前子进程的管道读端、写端都关闭
        exit(1);
    } 
    else if (pid > 0) //父进程
    {
        close(pipefd[0]); //关闭管道的读端，子进程读取控制命令
        mplayer_stdin_fd = pipefd[1]; //管道的写端，后续通过按键回调给管道写入指令，实现控制子进程mplayer
        mplayer_pid = pid; //父进程中返回子进程的id号
        
        //判断是否为自动结束
        pthread_create(&jud_auto_end, NULL, judge_mplayer_automatic_end, NULL);    
        //线程获取视频总播放时间及视频当前播放线程

        return 0;
    }

    return -1; //创建子进程失败
}

/*
    mplayer_send_cmd：mplayer发送命令的函数，往
*/
void mplayer_send_cmd(const char *cmd) 
{
    if(mplayer_stdin_fd > 0) 
    {
        dprintf(mplayer_stdin_fd, "%s\n", cmd); 
        fsync(mplayer_stdin_fd); //立即同步到管道文件，确保真正写入
    }
}

/*
    mplayer_stop: 杀死原来播放的进程
*/
void mplayer_stop() 
{
    if (mplayer_pid > 0) //只要之前创建过播放的子进程，那么全局变量mpplayer_pid > 0
    {
        pthread_cancel(jud_auto_end); //取消检测线程
        mplayer_send_cmd("quit"); //温柔结束, mplayer内部自己提供的指令quit，通过指令发送给mplayer,释放本身资源再退出
        kill(mplayer_pid, SIGKILL);
        waitpid(mplayer_pid, NULL, 0); //阻塞等待子进程结束，回收子进程资源
        mplayer_pid = -1; 
        close(mplayer_stdin_fd); //父进程关闭管道写端，此时该管道的读写端全部关闭，pipe无名管道会被系统自动回收
        mplayer_stdin_fd = -1;
    }
}

/*
    judge_mplayer_automatic_end: 线程用来判断mplayer的播放子进程是否正常自己播放完了结束的
    @arg: 线程函数所需参数
    返回值：
        void *
*/
void *judge_mplayer_automatic_end(void *arg) 
{
    pthread_detach(pthread_self()); //分离线程，当线程结束时，由系统自动回收资源
    while (1) 
    {
        if(mplayer_pid != -1) //有开启子进程播放，则mplayer_pid不会为-1
        {
            int status;
            pid_t wait_pid = waitpid(mplayer_pid, &status, 0); //阻塞等待mplayer播放子进程的结束
            if(wait_pid == mplayer_pid)
            {
                printf("mplayer automatic current file end, mplayer next video\n");
                
                mplayer_pid = -1; 
                close(mplayer_stdin_fd); 
                mplayer_stdin_fd = -1;

                mplayer_current = mplayer_current->next;
                mplayer_start(mplayer_current->data); //重新创建一个子进程来播放下一首
                return NULL; //当前判断自动结束线程结束
            }
        }
    }
}

/*
    mplayer_seek_increase: mplayer快进
*/
void mplayer_seek_increase() 
{
    mplayer_send_cmd("seek +5");
}

/*
    mplayer_seek_decrease: mplayer后退
*/
void mplayer_seek_decrease() 
{
    mplayer_send_cmd("seek -5");
}

/*
    mplayer_pause: mplayer暂停/继续
*/
void mplayer_pause() 
{
    mplayer_send_cmd("pause");
}

/*
    mplayer_next: 手动切换mplayer播放下一首
*/
void mplayer_next()
{
    mplayer_stop(); //停止当前播放的mplayer
    mplayer_current = mplayer_current->next;
    mplayer_start(mplayer_current->data); //重新创建子进程开始播放下一首
}

/*
    mplayer_prev: 手动切换mplayer播放上一首
*/
void mplayer_prev()
{
    mplayer_stop(); //停止当前播放的mplayer
    mplayer_current = mplayer_current->prev; //双向循环链表
    mplayer_start(mplayer_current->data); //重新创建子进程开始播放上一首
}

/*
    prev_btn_callback: 上一首按键回调函数
*/
void prev_btn_callback(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if(code == LV_EVENT_CLICKED)
    {
        mplayer_prev();
    }
}

/*
    next_btn_callback: 下一首按键回调函数
*/
void next_btn_callback(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if(code == LV_EVENT_CLICKED)
    {
        mplayer_next();
    }
}

/*
    pause_btn_callback: 暂停按键回调函数
*/
void pause_btn_callback(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if(code == LV_EVENT_CLICKED)
    {
        mplayer_pause();
    }
}

/*
    seek_inc_btn_callback: 快进按键回调函数
*/
void seek_inc_btn_callback(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if(code == LV_EVENT_CLICKED)
    {
        mplayer_seek_increase();
    }
}

/*
    seek_dec_btn_callback: 后退按键回调函数
*/
void seek_dec_btn_callback(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if(code == LV_EVENT_CLICKED)
    {
        mplayer_seek_decrease();
    }
}

/*
    slide_callbask:滑动条的回调
*/
// void slide_callbask(lv_event_t *e)
// {
//     //获取事件的类型
//     //lv_event_get_code(e);

//     if(第一次按下)
//     {
//         自动切换滑动条的标志位关闭
//     }
//     else if(手离开滑动条)
//     {
//         //获取滑动条的值
//         //根据值计算百分比，之前获取到视频的总时长， 50/100 * 视频总时长 = 进度条拖动到的视频时长
//         //往管道中写入指令 seek 视频时长...
//         //重新开启自动切换滑动条
//     }
// }
static lv_obj_t * slider =  NULL;
/*
    滑动条事件回调
*/
void myplay_slider_callback(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);

    if(code == LV_EVENT_PRESSED)
    {
        // TODO: 可以在这里暂停自动进度条更新
    }
    else if(code == LV_EVENT_RELEASED)
    {
        int32_t val = lv_slider_get_value(slider);   // 获取滑动条值
        char cmd[64];
        // 假设 slider 范围就是 0~100 百分比，seek 使用百分比跳转
        sprintf(cmd, "seek %d 1", val);
        mplayer_send_cmd(cmd);

        // TODO: 可以在这里恢复自动进度条更新
    }
}



/*
    mplayer_ui: mplayer音乐播放器的LVGL的ui界面
*/
void mplayer_ui()
{
    //创建上一首按键
    lv_obj_t *prev_btn = lv_button_create(mplayer_screen);
    lv_obj_add_event_cb(prev_btn, prev_btn_callback, LV_EVENT_CLICKED, NULL);
    lv_obj_set_pos(prev_btn, 0, 500);
    lv_obj_set_size(prev_btn, 150, 80);
    //创建标签
    lv_obj_t *label_prev_btn = lv_label_create(prev_btn);
    //创建样式
    static lv_style_t prev_btn_style;
    lv_style_init(&prev_btn_style);
    lv_style_set_text_color(&prev_btn_style,BLUE_COLOR);
    //添加字体到标签控件中
    static lv_font_t* font = &my_font_36;
    lv_style_set_text_font(&prev_btn_style,font);
    lv_obj_add_style(label_prev_btn , &prev_btn_style , LV_STATE_DEFAULT);
    lv_label_set_text(label_prev_btn, "上一首");


    //创建下一首按键
    lv_obj_t *next_btn = lv_button_create(mplayer_screen);
    lv_obj_add_event_cb(next_btn, next_btn_callback, LV_EVENT_CLICKED, NULL);
    lv_obj_set_pos(next_btn, 170, 500);
    lv_obj_set_size(next_btn, 150, 80);
    //创建标签
    lv_obj_t *label_next_btn = lv_label_create(next_btn);
    //创建样式
    static lv_style_t next_btn_style;
    lv_style_init(&next_btn_style);
    lv_style_set_text_color(&next_btn_style,BLUE_COLOR);
    //添加字体到标签控件中
    lv_style_set_text_font(&next_btn_style,font);
    lv_obj_add_style(label_next_btn , &next_btn_style , LV_STATE_DEFAULT);
    lv_label_set_text(label_next_btn, "下一首");


    //暂停按键
    lv_obj_t *pause_btn = lv_button_create(mplayer_screen);
    lv_obj_add_event_cb(pause_btn, pause_btn_callback, LV_EVENT_CLICKED, NULL);
    lv_obj_set_pos(pause_btn, 340, 500);
    lv_obj_set_size(pause_btn, 150, 80);
    //创建标签
    lv_obj_t *label_pause_btn = lv_label_create(pause_btn);
    //创建样式
    static lv_style_t pause_btn_style;
    lv_style_init(&pause_btn_style);
    lv_style_set_text_color(&pause_btn_style,BLUE_COLOR);
    //添加字体到标签控件中
    lv_style_set_text_font(&pause_btn_style,font);
    lv_obj_add_style(label_pause_btn , &pause_btn_style , LV_STATE_DEFAULT);
    lv_label_set_text(label_pause_btn, "暂停");

    //快进按键
    lv_obj_t *seek_inc_btn = lv_button_create(mplayer_screen);
    lv_obj_add_event_cb(seek_inc_btn, seek_inc_btn_callback, LV_EVENT_CLICKED, NULL);
    lv_obj_set_pos(seek_inc_btn, 510, 500);
    lv_obj_set_size(seek_inc_btn, 150, 80);
    //创建标签
    lv_obj_t *label_seek_inc_btn = lv_label_create(seek_inc_btn);
    //创建样式
    static lv_style_t seek_inc_btn_style;
    lv_style_init(&seek_inc_btn_style);
    lv_style_set_text_color(&seek_inc_btn_style,BLUE_COLOR);
    //添加字体到标签控件中
    lv_style_set_text_font(&seek_inc_btn_style,font);
    lv_obj_add_style(label_seek_inc_btn , &seek_inc_btn_style , LV_STATE_DEFAULT);
    lv_label_set_text(label_seek_inc_btn, "快进");

    //后退按键
    lv_obj_t *seek_dec_btn = lv_button_create(mplayer_screen);
    lv_obj_add_event_cb(seek_dec_btn, seek_dec_btn_callback, LV_EVENT_CLICKED, NULL);
    lv_obj_set_pos(seek_dec_btn, 680, 500);
    lv_obj_set_size(seek_dec_btn, 150, 80);
    //创建标签
    lv_obj_t *label_seek_dec_btn = lv_label_create(seek_dec_btn);
    //创建样式
    static lv_style_t seek_dec_btn_style;
    lv_style_init(&seek_dec_btn_style);
    lv_style_set_text_color(&seek_dec_btn_style,BLUE_COLOR);
    //添加字体到标签控件中
    lv_style_set_text_font(&seek_dec_btn_style,font);
    lv_obj_add_style(label_seek_dec_btn , &seek_dec_btn_style , LV_STATE_DEFAULT);
    lv_label_set_text(label_seek_dec_btn, "后退");

    //初始化滑动条
    slider = lv_slider_create(mplayer_screen);
    lv_obj_set_size(slider, 1024, 25);
    lv_obj_set_pos(slider, 0, 475);
    lv_slider_set_range(slider, 0, 100);

    //绑定滑动条回调（滑动条随着视频播放进度自动往后移动、滑动条手动移动）
    lv_obj_add_event_cb(slider, myplay_slider_callback, LV_EVENT_ALL, NULL);

    lv_screen_load(mplayer_screen);
}

void mplayer_test()
{
    //获取路径链表
    Bilinklist *head = create_circle_bilinklist(); //创建一个双向循环链表

    //遍历路径添加节点到路径链表，把指定目录下所有为.mp4 结尾和 .avi结尾的文件路径保存在链表中
    recursion_dir("/dxb/video", head);

    //初始化mplayer界面
    mplayer_screen = lv_obj_create(NULL); //创建一个屏幕
    mplayer_ui();

    mplayer_current = head->first;
    mplayer_start(mplayer_current->data);
}
