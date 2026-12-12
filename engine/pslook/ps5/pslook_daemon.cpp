extern "C" {
#include "third_party/nines/include/proc.h"
}
#include <ps5/kernel.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <dirent.h>
#include <unistd.h>
#include <signal.h>
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

struct iovec { void* iov_base; std::size_t iov_len; };
extern "C" int nmount(struct iovec*, unsigned int, int);

extern "C" bool Inject_Toolbox(int pid,std::uint8_t* elf);
extern "C" int sceKernelSendNotificationRequest(int,void*,std::size_t,int);
extern "C" std::uint8_t pslook_shellui_elf_start[];

namespace {
bool sdk_offset_profile_supported(std::uint32_t fw) {
    switch (fw & 0xffff0000U) {
    case 0x04030000U: case 0x04500000U: case 0x04510000U:
    case 0x05000000U: case 0x05020000U: case 0x05100000U: case 0x05500000U:
    case 0x06000000U: case 0x06020000U: case 0x06500000U:
    case 0x07000000U: case 0x07010000U: case 0x07200000U:
    case 0x07400000U: case 0x07600000U: case 0x07610000U:
    case 0x08000000U: case 0x08200000U: case 0x08400000U: case 0x08600000U:
    case 0x09000000U: case 0x09050000U: case 0x09200000U:
    case 0x09400000U: case 0x09600000U:
    case 0x10000000U: case 0x10010000U: case 0x10200000U:
    case 0x10400000U: case 0x10600000U:
    case 0x11000000U: case 0x11200000U: case 0x11400000U: case 0x11600000U:
    case 0x12000000U: case 0x12020000U: case 0x12200000U:
    case 0x12400000U: case 0x12600000U: case 0x12700000U:
    case 0x13000000U: case 0x13200000U: case 0x13400000U:
    case 0x13420000U: case 0x13600000U:
        return true;
    default:
        return false;
    }
}

void format_firmware(std::uint32_t fw, char* out, std::size_t out_size) {
    const unsigned major_bcd = (fw >> 24) & 0xffU;
    const unsigned minor_bcd = (fw >> 16) & 0xffU;
    const unsigned major = (major_bcd >> 4) * 10U + (major_bcd & 0x0fU);
    const unsigned minor = (minor_bcd >> 4) * 10U + (minor_bcd & 0x0fU);
    std::snprintf(out, out_size, "%u.%02u", major, minor);
}

constexpr const char* kMedia="/data/wallpaper";
constexpr const char* kVideo="/data/wallpaper/1.mp4";
constexpr const char* kControlDir="/system_tmp/pslook";
constexpr const char* kControlFile="/system_tmp/pslook/video.txt";
constexpr const char* kMediaInShell="/system_tmp/pslook_media";
constexpr const char* kStopFile="/system_tmp/pslook/stop";
std::vector<std::string> g_mounts;
int g_ui_socket=-1;
pid_t g_shellui_started_pid=-1;

void open_ui_channel() {
    g_ui_socket=socket(AF_INET,SOCK_DGRAM,0);
    if(g_ui_socket<0)return;
    int reuse=1;
    (void)setsockopt(g_ui_socket,SOL_SOCKET,SO_REUSEADDR,&reuse,sizeof(reuse));
    sockaddr_in addr{};
    addr.sin_family=AF_INET;
    addr.sin_port=htons(9051);
    addr.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    if(bind(g_ui_socket,reinterpret_cast<sockaddr*>(&addr),sizeof(addr))!=0) {
        close(g_ui_socket);
        g_ui_socket=-1;
        return;
    }
    (void)fcntl(g_ui_socket,F_SETFL,O_NONBLOCK);
}

void poll_ui_channel() {
    if(g_ui_socket<0)return;
    for(;;) {
        char packet[1500]{};
        const ssize_t n=recvfrom(g_ui_socket,packet,sizeof(packet)-1,0,nullptr,nullptr);
        if(n<0) {
            if(errno==EAGAIN || errno==EWOULDBLOCK)break;
            break;
        }
        if(n<1)continue;
        packet[n]=0;
        const char kind=packet[0];
        const char* body=packet+1;
        const std::size_t body_len=static_cast<std::size_t>(n-1);
        if(kind=='L') {
            const int fd=open("/system_tmp/pslook/shellui.log",O_WRONLY|O_CREAT|O_APPEND,0666);
            if(fd>=0) {
                (void)write(fd,body,body_len);
                if(body_len==0 || body[body_len-1]!='\\n')(void)write(fd,"\\n",1);
                close(fd);
            }
            const char* marker=std::strstr(body,"PSLook ShellUI module starting (pid ");
            if(marker) {
                int parsed=0;
                if(std::sscanf(marker,"PSLook ShellUI module starting (pid %d)",&parsed)==1 && parsed>1)
                    g_shellui_started_pid=static_cast<pid_t>(parsed);
            }
        } else if(kind=='S') {
            const int fd=open("/system_tmp/pslook/status.txt",O_WRONLY|O_CREAT|O_TRUNC,0666);
            if(fd>=0) {
                (void)write(fd,body,body_len);
                (void)write(fd,"\\n",1);
                close(fd);
            }
        }
    }
}

void notify(const char* message) {
    struct Request { char unused[45]; char message[3075]; } req{};
    std::snprintf(req.message,sizeof(req.message),"%s",message);
    (void)sceKernelSendNotificationRequest(0,&req,sizeof(req),0);
}

bool is_directory(const char* path) {
    struct stat st{};
    return stat(path,&st)==0 && S_ISDIR(st.st_mode);
}

bool mount_media_at(const std::string& point) {
    for(const auto& mounted:g_mounts) if(mounted==point) return true;
    if(!is_directory(point.c_str()) && mkdir(point.c_str(),0777)!=0 && errno!=EEXIST)
        return false;
    (void)unmount(point.c_str(),MNT_FORCE);
    char type[]="nullfs", key_type[]="fstype", key_path[]="fspath", key_target[]="target";
    char target[256];
    std::snprintf(target,sizeof(target),"%s",kMedia);
    iovec iov[]={
        {key_type,sizeof(key_type)},{type,sizeof(type)},
        {key_path,sizeof(key_path)},{const_cast<char*>(point.c_str()),point.size()+1},
        {key_target,sizeof(key_target)},{target,std::strlen(target)+1}
    };
    if(nmount(iov,6,MNT_RDONLY)!=0)return false;
    g_mounts.push_back(point);
    return true;
}

bool mount_media_everywhere() {
    (void)mount_media_at(kMediaInShell);
    DIR* dir=opendir("/mnt/sandbox");
    if(dir) {
        while(dirent* entry=readdir(dir)) {
            if(entry->d_name[0]=='.')continue;
            std::string root="/mnt/sandbox/";
            root+=entry->d_name;
            root+="/system_tmp";
            if(!is_directory(root.c_str()))continue;
            root+="/pslook_media";
            (void)mount_media_at(root);
        }
        closedir(dir);
    }
    return !g_mounts.empty();
}

void unmount_media() {
    for(const auto& point:g_mounts)(void)unmount(point.c_str(),MNT_FORCE);
    g_mounts.clear();
}

bool validate_video() {
    const int fd=open(kVideo,O_RDONLY);
    if(fd<0)return false;
    std::uint8_t header[12]{};
    const auto n=read(fd,header,sizeof(header));
    close(fd);
    return n==static_cast<ssize_t>(sizeof(header)) &&
           std::memcmp(header+4,"ftyp",4)==0;
}

bool wait_for_module(pid_t pid) {
    for(int i=0;i<60;++i) {
        poll_ui_channel();
        if(g_shellui_started_pid==pid)return true;
        usleep(100000);
    }
    return false;
}

bool write_control() {
    (void)mkdir(kControlDir,0777);
    const int fd=open(kControlFile,O_WRONLY|O_CREAT|O_TRUNC,0666);
    if(fd<0)return false;
    const char line[]="/system_tmp/pslook_media/1.mp4\nmode=sony\n";
    const bool ok=write(fd,line,sizeof(line)-1)==static_cast<ssize_t>(sizeof(line)-1);
    fsync(fd);
    close(fd);
    return ok;
}

pid_t shellui_pid() {
    struct proc_ref* p=find_proc_by_name("SceShellUI");
    if(!p)return -1;
    const pid_t pid=p->pid;
    std::free(p);
    return pid;
}

bool daemon_already_running() {
    const int fd=open("/system_tmp/pslook/daemon.pid",O_RDONLY);
    if(fd<0)return false;
    char buf[32]{};
    const auto n=read(fd,buf,sizeof(buf)-1);
    close(fd);
    if(n<=0)return false;
    const pid_t old=static_cast<pid_t>(std::atoi(buf));
    return old>1 && old!=getpid() && kill(old,0)==0;
}

void write_daemon_pid() {
    (void)mkdir(kControlDir,0777);
    char buf[32];
    const int n=std::snprintf(buf,sizeof(buf),"%d\n",static_cast<int>(getpid()));
    const int fd=open("/system_tmp/pslook/daemon.pid",O_WRONLY|O_CREAT|O_TRUNC,0666);
    if(fd>=0){(void)write(fd,buf,static_cast<std::size_t>(n));close(fd);}
}
}

int main(int,char**) {
    const std::uint32_t firmware = kernel_get_fw_version();
    if (!sdk_offset_profile_supported(firmware)) {
        char message[160];
        std::snprintf(message, sizeof(message),
                      "PSLook: firmware 0x%08x has no matching SDK offset profile.",
                      static_cast<unsigned>(firmware));
        notify(message);
        return 5;
    }
    char firmware_name[16];
    format_firmware(firmware, firmware_name, sizeof(firmware_name));
    if(daemon_already_running()) {
        notify("PSLook is already running.");
        return 0;
    }
    if(!validate_video()) {
        notify("PSLook: put a valid MP4 at /data/wallpaper/1.mp4 first.");
        return 2;
    }
    write_daemon_pid();
    open_ui_channel();
    if(g_ui_socket<0) notify("PSLook: could not open ShellUI diagnostics channel.");
    if(!mount_media_everywhere()) {
        notify("PSLook: could not mount /data/wallpaper into the ShellUI sandbox.");
        return 3;
    }
    if(!write_control()) {
        unmount_media();
        notify("PSLook: could not write the wallpaper control file.");
        return 4;
    }

    char started[128];
    std::snprintf(started, sizeof(started), "PSLook: Home wallpaper engine started on FW %s.", firmware_name);
    notify(started);
    pid_t injected=-1;
    int retry=0;
    while(access(kStopFile,F_OK)!=0) {
        poll_ui_channel();
        const pid_t current=shellui_pid();
        if(current>1 && current!=injected) {
            if(!mount_media_everywhere() || !write_control()) {
                notify("PSLook: media mount or control-file setup failed.");
                sleep(3);
                continue;
            }
            char message[128];
            std::snprintf(message,sizeof(message),"PSLook: connecting to Home (ShellUI PID %d).",static_cast<int>(current));
            notify(message);
            g_shellui_started_pid=-1;
            if(Inject_Toolbox(current,pslook_shellui_elf_start) && wait_for_module(current)) {
                injected=current;
                retry=0;
                notify("PSLook: Home background module is running.");
            } else {
                ++retry;
                notify("PSLook: ShellUI module did not start; will retry.");
                sleep(retry<5?2:5);
            }
        }
        sleep(2);
    }

    {
        const int fd=open(kControlFile,O_WRONLY|O_CREAT|O_TRUNC,0666);
        if(fd>=0){const char off[]="off\n";(void)write(fd,off,sizeof(off)-1);close(fd);}
        sleep(3); // allow the UI-thread player shutdown to finish before unmounting its media
    }
    unmount_media();
    if(g_ui_socket>=0)close(g_ui_socket);
    (void)unlink(kControlFile);
    (void)unlink(kStopFile);
    (void)unlink("/system_tmp/pslook/injected");
    (void)unlink("/system_tmp/pslook/daemon.pid");
    notify("PSLook stopped. Home will return to its normal background after ShellUI restarts.");
    return 0;
}
