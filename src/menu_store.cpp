#include "menu_state.hpp"
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <sys/stat.h>
namespace scmenu {
#ifdef SC_DAILY
#define SC_PROFILE "/fs/sda1/opt/hmi/data/ID5/Plugins/SpeedCam/profile"
#elif !defined(SC_PROFILE)
#define SC_PROFILE "/fs/ram5/speedcam-settings-v1"
#endif
static const char path[]=SC_PROFILE;
static const char part[]=SC_PROFILE ".part";
bool readState(State& s){
    struct stat st;
    if(lstat(path,&st)!=0 || !S_ISREG(st.st_mode) || st.st_size!=4)return false;
    int fd=open(path,O_RDONLY);
    if(fd<0)return false;
    unsigned word=0;
    bool ok=read(fd,&word,sizeof word)==sizeof word;
    close(fd);
    return ok && s.decode(word);
}
bool writeState(State s){
    int fd=open(part,O_WRONLY|O_CREAT|O_EXCL,0600);
    if(fd<0)return false;
    unsigned word=s.encode();
    bool ok=write(fd,&word,sizeof word)==sizeof word;
    if(close(fd)!=0)ok=false;
    if(ok && rename(part,path)==0)return true;
    unlink(part);
    return false;
}
}
