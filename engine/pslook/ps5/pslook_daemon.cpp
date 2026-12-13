extern "C" {
#include "third_party/nines/include/proc.h"
}
#include <ps5/kernel.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/sysctl.h>
#include <sys/user.h>
#include <sys/proc.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <dirent.h>
#include <unistd.h>
#include <signal.h>
#include <cerrno>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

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
constexpr const char* kDaemonLog="/system_tmp/pslook/daemon.log";

void daemon_log(const char* fmt, ...) {
    char message[1400];
    va_list ap;
    va_start(ap, fmt);
    const int n=std::vsnprintf(message,sizeof(message)-2,fmt,ap);
    va_end(ap);
    if(n<0)return;
    const std::size_t len=static_cast<std::size_t>(n)<sizeof(message)-2?static_cast<std::size_t>(n):sizeof(message)-2;
    message[len]='\n';
    const int fd=open(kDaemonLog,O_WRONLY|O_CREAT|O_APPEND,0666);
    if(fd<0)return;
    (void)write(fd,message,len+1);
    (void)fsync(fd);
    close(fd);
}
std::vector<std::string> g_mounts;
int g_ui_socket=-1;
pid_t g_shellui_started_pid=-1;

void open_ui_channel() {
    daemon_log("IPC: opening UDP socket for ShellUI diagnostics on 127.0.0.1:9051");
    g_ui_socket=socket(AF_INET,SOCK_DGRAM,0);
    if(g_ui_socket<0){daemon_log("IPC: socket() failed errno=%d (%s)",errno,std::strerror(errno));return;}
    int reuse=1;
    (void)setsockopt(g_ui_socket,SOL_SOCKET,SO_REUSEADDR,&reuse,sizeof(reuse));
    sockaddr_in addr{};
    addr.sin_family=AF_INET;
    addr.sin_port=htons(9051);
    addr.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    if(bind(g_ui_socket,reinterpret_cast<sockaddr*>(&addr),sizeof(addr))!=0) {
        daemon_log("IPC: bind() failed errno=%d (%s)",errno,std::strerror(errno));
        close(g_ui_socket);
        g_ui_socket=-1;
        return;
    }
    const int flags=fcntl(g_ui_socket,F_GETFL,0);
    if(flags<0 || fcntl(g_ui_socket,F_SETFL,flags|O_NONBLOCK)!=0)
        daemon_log("IPC: nonblocking setup failed errno=%d (%s)",errno,std::strerror(errno));
    else daemon_log("IPC: UDP diagnostics listener ready (fd=%d)",g_ui_socket);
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
            daemon_log("IPC RX ShellUI log: %.*s",static_cast<int>(body_len),body);
            const int fd=open("/system_tmp/pslook/shellui.log",O_WRONLY|O_CREAT|O_APPEND,0666);
            if(fd>=0) {
                (void)write(fd,body,body_len);
                if(body_len==0 || body[body_len-1]!='\n')(void)write(fd,"\n",1);
                close(fd);
            }
            const char* marker=std::strstr(body,"PSLook ShellUI module starting (pid ");
            if(marker) {
                int parsed=0;
                if(std::sscanf(marker,"PSLook ShellUI module starting (pid %d)",&parsed)==1 && parsed>1)
                    g_shellui_started_pid=static_cast<pid_t>(parsed);
            }
        } else if(kind=='S') {
            daemon_log("IPC RX ShellUI status: %.*s",static_cast<int>(body_len),body);
            const int fd=open("/system_tmp/pslook/status.txt",O_WRONLY|O_CREAT|O_TRUNC,0666);
            if(fd>=0) {
                (void)write(fd,body,body_len);
                (void)write(fd,"\n",1);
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
    if(!is_directory(point.c_str()) && mkdir(point.c_str(),0777)!=0 && errno!=EEXIST) {
        daemon_log("MOUNT: mkdir(%s) failed errno=%d (%s)",point.c_str(),errno,std::strerror(errno));
        return false;
    }
    (void)unmount(point.c_str(),MNT_FORCE);
    char type[]="nullfs", key_type[]="fstype", key_path[]="fspath", key_target[]="target";
    char target[256];
    std::snprintf(target,sizeof(target),"%s",kMedia);
    iovec iov[]={
        {key_type,sizeof(key_type)},{type,sizeof(type)},
        {key_path,sizeof(key_path)},{const_cast<char*>(point.c_str()),point.size()+1},
        {key_target,sizeof(key_target)},{target,std::strlen(target)+1}
    };
    if(nmount(iov,6,MNT_RDONLY)!=0) {
        daemon_log("MOUNT: nullfs %s -> %s failed errno=%d (%s)",kMedia,point.c_str(),errno,std::strerror(errno));
        return false;
    }
    g_mounts.push_back(point);
    daemon_log("MOUNT: nullfs %s -> %s succeeded (read-only)",kMedia,point.c_str());
    return true;
}

bool mount_media_everywhere() {
    daemon_log("MOUNT: scanning ShellUI and sandbox mount points");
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
    daemon_log("MOUNT: completed; active mount count=%u",static_cast<unsigned>(g_mounts.size()));
    return !g_mounts.empty();
}

void unmount_media() {
    for(const auto& point:g_mounts) {
        const int rc=unmount(point.c_str(),MNT_FORCE);
        daemon_log("MOUNT: unmount %s rc=%d errno=%d (%s)",point.c_str(),rc,rc==0?0:errno,rc==0?"ok":std::strerror(errno));
    }
    g_mounts.clear();
}

bool validate_video() {
    daemon_log("MEDIA: validating %s",kVideo);
    const int fd=open(kVideo,O_RDONLY);
    if(fd<0){daemon_log("MEDIA: open failed errno=%d (%s)",errno,std::strerror(errno));return false;}
    std::uint8_t header[12]{};
    const auto n=read(fd,header,sizeof(header));
    close(fd);
    const bool ok=n==static_cast<ssize_t>(sizeof(header)) && std::memcmp(header+4,"ftyp",4)==0;
    daemon_log("MEDIA: header bytes=%ld ftyp=%s result=%s",static_cast<long>(n),n>=8 && std::memcmp(header+4,"ftyp",4)==0?"yes":"no",ok?"valid":"invalid");
    return ok;
}

bool wait_for_module(pid_t pid) {
    daemon_log("INJECT: waiting up to 6s for ShellUI module start marker (target PID=%d)",static_cast<int>(pid));
    for(int i=0;i<60;++i) {
        poll_ui_channel();
        if(g_shellui_started_pid==pid){daemon_log("INJECT: received module-start marker for PID=%d after %d ms",static_cast<int>(pid),(i+1)*100);return true;}
        usleep(100000);
    }
    daemon_log("INJECT: timed out waiting for ShellUI module start marker (target PID=%d; last marker PID=%d)",static_cast<int>(pid),static_cast<int>(g_shellui_started_pid));
    return false;
}

bool write_control() {
    (void)mkdir(kControlDir,0777);
    const int fd=open(kControlFile,O_WRONLY|O_CREAT|O_TRUNC,0666);
    if(fd<0){daemon_log("CONTROL: open(%s) failed errno=%d (%s)",kControlFile,errno,std::strerror(errno));return false;}
    const char line[]="/system_tmp/pslook_media/1.mp4\nmode=sony\n";
    const bool ok=write(fd,line,sizeof(line)-1)==static_cast<ssize_t>(sizeof(line)-1);
    const int sync_rc=fsync(fd);
    close(fd);
    daemon_log("CONTROL: wrote %s (%s), fsync rc=%d",kControlFile,ok?"success":"short write",sync_rc);
    return ok;
}

pid_t shellui_pid() {
    static_assert(offsetof(struct kinfo_proc, ki_structsize) == 0,
                  "Unexpected PS5 kinfo_proc size-field offset");
    static_assert(offsetof(struct kinfo_proc, ki_pid) == 72,
                  "Unexpected PS5 kinfo_proc PID offset");
    static_assert(offsetof(struct kinfo_proc, ki_comm) == 447,
                  "Unexpected PS5 kinfo_proc command-name offset");

    int mib[] = { CTL_KERN, KERN_PROC, KERN_PROC_PROC, 0 };
    for (int attempt=0; attempt<3; ++attempt) {
        size_t capacity=0;
        if (sysctl(mib,4,nullptr,&capacity,nullptr,0)!=0) {
            const int e=errno;
            daemon_log("PROCESS: sysctl size query failed errno=%d (%s)",e,std::strerror(e));
            return -1;
        }
        if (capacity==0) {
            daemon_log("PROCESS: sysctl returned an empty process snapshot");
            return -1;
        }
        auto* data=static_cast<unsigned char*>(std::malloc(capacity));
        if(!data) {
            daemon_log("PROCESS: malloc(%lu) failed",(unsigned long)capacity);
            return -1;
        }
        size_t used=capacity;
        if(sysctl(mib,4,data,&used,nullptr,0)!=0 || used>capacity) {
            const int e=errno;
            std::free(data);
            if(e==ENOMEM && attempt<2) {
                daemon_log("PROCESS: process snapshot raced with process changes; retry %d",attempt+1);
                continue;
            }
            daemon_log("PROCESS: sysctl process read failed capacity=%lu errno=%d (%s)",
                       (unsigned long)capacity,e,std::strerror(e));
            return -1;
        }

        const unsigned char* cursor=data;
        size_t remaining=used;
        size_t count=0;
        pid_t found=-1;
        bool malformed=false;
        static bool dumped=false;
        while(remaining>0) {
            if(remaining<sizeof(int)) { malformed=true; break; }
            int record_size=0;
            std::memcpy(&record_size,cursor,sizeof(record_size));
            const size_t minimum=offsetof(struct kinfo_proc,ki_comm)+sizeof(((struct kinfo_proc*)nullptr)->ki_comm);
            if(record_size<=0 || (size_t)record_size<minimum || (size_t)record_size>remaining) {
                daemon_log("PROCESS: malformed kinfo_proc record size=%d remaining=%lu",
                           record_size,(unsigned long)remaining);
                malformed=true;
                break;
            }
            pid_t pid=-1;
            char comm[sizeof(((struct kinfo_proc*)nullptr)->ki_comm)]={0};
            std::memcpy(&pid,cursor+offsetof(struct kinfo_proc,ki_pid),sizeof(pid));
            std::memcpy(comm,cursor+offsetof(struct kinfo_proc,ki_comm),sizeof(comm));
            ++count;
            if(!dumped)
                daemon_log("PROCESS: entry pid=%d comm='%.*s' record_size=%d",
                           (int)pid,(int)sizeof(comm),comm,record_size);
            if(pid>1 && std::strcmp(comm,"SceShellUI")==0) {
                const intptr_t proc=kernel_get_proc(pid);
                static pid_t last_match_pid=-1;
                static intptr_t last_match_proc=0;
                if(proc!=0) {
                    if(pid!=last_match_pid || proc!=last_match_proc) {
                        daemon_log("PROCESS: SceShellUI confirmed pid=%d kernel_get_proc=%p",
                                   (int)pid,(void*)proc);
                        last_match_pid=pid;
                        last_match_proc=proc;
                    }
                    found=pid;
                } else if(last_match_pid==pid) {
                    daemon_log("PROCESS: kernel_get_proc lost SceShellUI pid=%d", (int)pid);
                    last_match_pid=-1;
                    last_match_proc=0;
                }
            }
            cursor+=(size_t)record_size;
            remaining-=(size_t)record_size;
        }
        if(!dumped) {
            daemon_log("PROCESS: process table dump complete; records=%lu malformed=%s",
                       (unsigned long)count,malformed?"yes":"no");
            dumped=true;
        }
        std::free(data);
        if(malformed) return -1;
        static pid_t last=-1;
        if(found!=last) {
            daemon_log("PROCESS: SceShellUI lookup result=%d (previous=%d)",
                       (int)found,(int)last);
            last=found;
        }
        return found;
    }
    return -1;
}

bool daemon_already_running() {
    const int fd=open("/system_tmp/pslook/daemon.pid",O_RDONLY);
    if(fd<0){daemon_log("GUARD: no existing daemon.pid (errno=%d)",errno);return false;}
    char buf[32]{};
    const auto n=read(fd,buf,sizeof(buf)-1);
    close(fd);
    if(n<=0){daemon_log("GUARD: daemon.pid is empty/unreadable");return false;}
    const pid_t old=static_cast<pid_t>(std::atoi(buf));
    const int alive=(old>1 && old!=getpid())?kill(old,0): -1;
    daemon_log("GUARD: stored PID=%d current PID=%d kill_rc=%d errno=%d",static_cast<int>(old),static_cast<int>(getpid()),alive,alive==0?0:errno);
    return old>1 && old!=getpid() && alive==0;
}

void write_daemon_pid() {
    (void)mkdir(kControlDir,0777);
    char buf[32];
    const int n=std::snprintf(buf,sizeof(buf),"%d\n",static_cast<int>(getpid()));
    const int fd=open("/system_tmp/pslook/daemon.pid",O_WRONLY|O_CREAT|O_TRUNC,0666);
    if(fd>=0){const ssize_t wr=write(fd,buf,static_cast<std::size_t>(n));close(fd);daemon_log("GUARD: wrote daemon.pid=%d bytes=%ld",static_cast<int>(getpid()),static_cast<long>(wr));}
    else daemon_log("GUARD: could not write daemon.pid errno=%d (%s)",errno,std::strerror(errno));
}
}

extern "C" void pslook_inject_log(const char* fmt, ...) {
    char message[1000];
    va_list ap;
    va_start(ap, fmt);
    const int n=std::vsnprintf(message,sizeof(message),fmt,ap);
    va_end(ap);
    if(n>=0) daemon_log("INJECTOR: %s",message);
}

int main(int,char**) {
    (void)mkdir(kControlDir,0777);
    daemon_log("============================================================");
    daemon_log("PSLook daemon entry; PID=%d; build=full-diagnostics",static_cast<int>(getpid()));
    const std::uint32_t firmware = kernel_get_fw_version();
    daemon_log("SYSTEM: kernel_get_fw_version=0x%08x",static_cast<unsigned>(firmware));
    if (!sdk_offset_profile_supported(firmware)) {
        char message[160];
        std::snprintf(message, sizeof(message),
                      "PSLook: firmware 0x%08x has no matching SDK offset profile.",
                      static_cast<unsigned>(firmware));
        daemon_log("ABORT: unsupported firmware profile 0x%08x",static_cast<unsigned>(firmware));
        notify(message);
        return 5;
    }
    char firmware_name[16];
    format_firmware(firmware, firmware_name, sizeof(firmware_name));
    daemon_log("SYSTEM: decoded firmware=%s",firmware_name);
    if(daemon_already_running()) {
        daemon_log("EXIT: another PSLook daemon is already alive");
        notify("PSLook is already running.");
        return 0;
    }
    if(!validate_video()) {
        daemon_log("ABORT: media validation failed");
        notify("PSLook: put a valid MP4 at /data/wallpaper/1.mp4 first.");
        return 2;
    }
    write_daemon_pid();
    open_ui_channel();
    if(g_ui_socket<0) {daemon_log("WARN: ShellUI diagnostics UDP channel unavailable; daemon.log remains active");notify("PSLook: could not open ShellUI diagnostics channel.");}
    if(!mount_media_everywhere()) {
        daemon_log("ABORT: no media mount points succeeded");
        notify("PSLook: could not mount /data/wallpaper into the ShellUI sandbox.");
        return 3;
    }
    if(!write_control()) {
        daemon_log("ABORT: failed to create control file");
        unmount_media();
        notify("PSLook: could not write the wallpaper control file.");
        return 4;
    }

    char started[128];
    std::snprintf(started, sizeof(started), "PSLook: Home wallpaper engine started on FW %s.", firmware_name);
    daemon_log("STARTED: firmware=%s; video=%s; control=%s; active_mounts=%u",firmware_name,kVideo,kControlFile,static_cast<unsigned>(g_mounts.size()));
    notify(started);
    pid_t injected=-1;
    bool injection_attempted=false;
    int retry=0;
    daemon_log("LOOP: entering ShellUI discovery/injection loop; automatic injection is limited to one attempt per daemon lifetime; stop file=%s",kStopFile);
    while(access(kStopFile,F_OK)!=0) {
        poll_ui_channel();
        const pid_t current=shellui_pid();
        static pid_t last_candidate=-2;
        static pid_t last_injected=-2;
        if(current!=last_candidate || injected!=last_injected) {
            daemon_log("LOOP: injection decision current=%d injected=%d",
                       static_cast<int>(current),static_cast<int>(injected));
            last_candidate=current;
            last_injected=injected;
        }
        if(!injection_attempted && current>1 && current!=injected) {
            // Fail closed: never re-run a process injection after a missing/ambiguous
            // startup acknowledgement. ShellUI may have restarted or may still be
            // executing the first module; a second attempt risks destabilizing it.
            injection_attempted=true;
            daemon_log("INJECT: one-shot attempt consumed for PID=%d; no automatic reinjection will occur",static_cast<int>(current));
            daemon_log("INJECT: branch entered current=%d injected=%d",
                       static_cast<int>(current),static_cast<int>(injected));
            daemon_log("INJECT: preparing media/control for ShellUI PID=%d",static_cast<int>(current));
            if(!mount_media_everywhere() || !write_control()) {
                daemon_log("INJECT: media mount/control preparation failed for PID=%d",static_cast<int>(current));
                notify("PSLook: media mount or control-file setup failed.");
                sleep(3);
                continue;
            }
            char message[128];
            std::snprintf(message,sizeof(message),"PSLook: connecting to Home (ShellUI PID %d).",static_cast<int>(current));
            notify(message);
            g_shellui_started_pid=-1;
            daemon_log("INJECT: calling Inject_Toolbox(target PID=%d, embedded ELF=%p)",static_cast<int>(current),pslook_shellui_elf_start);
            const bool inject_ok=Inject_Toolbox(current,pslook_shellui_elf_start);
            daemon_log("INJECT: Inject_Toolbox returned %s for PID=%d",inject_ok?"true":"false",static_cast<int>(current));
            if(inject_ok && wait_for_module(current)) {
                injected=current;
                retry=0;
                daemon_log("INJECT: SUCCESS; ShellUI PID=%d accepted module-start marker",static_cast<int>(current));
                notify("PSLook: Home background module is running.");
            } else {
                ++retry;
                daemon_log("INJECT: FAILURE for PID=%d; inject_ok=%d retry=%d",static_cast<int>(current),inject_ok?1:0,retry);
                notify("PSLook: module start was not confirmed. Automatic retries are disabled; stop PSLook before another attempt.");
                sleep(2);
            }
        }
        sleep(2);
    }

    daemon_log("STOP: stop file detected; requesting wallpaper shutdown");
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
    daemon_log("STOP: cleanup complete; daemon exiting");
    notify("PSLook stopped. Home will return to its normal background after ShellUI restarts.");
    return 0;
}
