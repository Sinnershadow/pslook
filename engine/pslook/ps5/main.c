#include <fcntl.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>

#define WALLPAPER_PATH "/data/wallpaper/1.mp4"

typedef struct notify_request {
    char useless1[45];
    char message[3075];
} notify_request_t;

int sceKernelSendNotificationRequest(int device, notify_request_t* request,
                                     size_t size, int blocking);

static void notify_user(const char* message) {
    notify_request_t request;
    memset(&request, 0, sizeof(request));
    strncpy(request.message, message, sizeof(request.message) - 1);
    (void)sceKernelSendNotificationRequest(0, &request, sizeof(request), 0);
}

int main(void) {
    unsigned char header[12];
    const int fd = open(WALLPAPER_PATH, O_RDONLY);

    if (fd < 0) {
        notify_user("PSLook probe: /data/wallpaper/1.mp4 was not found.");
        return 1;
    }

    const ssize_t count = read(fd, header, sizeof(header));
    (void)close(fd);

    if (count != (ssize_t)sizeof(header)) {
        notify_user("PSLook probe: file exists but is too short to identify.");
        return 2;
    }

    if (memcmp(header + 4, "ftyp", 4) != 0) {
        notify_user("PSLook probe: file found, but MP4 signature was not recognized.");
        return 3;
    }

    notify_user("PSLook probe: 1.mp4 found. Video playback is not in this build yet.");
    return 0;
}
