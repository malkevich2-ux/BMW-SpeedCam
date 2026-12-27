#pragma once
#include "qnxmini.h"
namespace bridge {void pulse();}
static nbte::Timer heartbeat;
static void beat(){
    if(auto app=nbte::app()){
        bridge::pulse();
        heartbeat.start(app,1000,&beat);
    }
}
static int dailySpawn(){
    int fd=open("/dev/null",O_RDWR);
    if(fd<0)return -1;
    int fds[]={fd,fd,fd};
    qm_inheritance inh={};
    inh.flags=QM_SPAWN_SETGROUP|QM_SPAWN_SETSIGMASK|QM_SPAWN_SETSIGDEF;
    inh.sigdefault[0]=inh.sigdefault[1]=~0ul;
    char shell[]="/bin/sh", file[]="/fs/sda1/opt/hmi/data/ID5/Plugins/SpeedCam/daily.sh";
    char path[]="PATH=/proc/boot:/bin:/usr/bin:/sbin:/usr/sbin:/opt/sys/bin:/opt/sys/sbin";
    char libs[]="LD_LIBRARY_PATH=/opt/sys/lib:/fs/sda0/opt/sys/lib:/proc/boot:/boot/lib:/lib";
    char* args[]={shell,file,0};
    char* env[]={path,libs,0};
    int pid=spawn(shell,3,fds,&inh,args,env);
    close(fd);
    return pid;
}
