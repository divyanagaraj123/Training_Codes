#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <linux/videodev2.h>

#define DEVICE "/dev/video0"
#define WIDTH  640
#define HEIGHT 480

struct buffer {
    void   *start;
    size_t  length;
};

static int fd;
static struct buffer *buffers;

/* 1. Open device */
int open_device()
{
    fd = open(DEVICE, O_RDWR);
    if (fd < 0) {
        perror("Cannot open device");
        return -1;
    }
    return 0;
}

/* 2. Set video format */
int set_format()
{
    struct v4l2_format fmt;
    memset(&fmt, 0, sizeof(fmt));

    fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    fmt.fmt.pix.width = WIDTH;
    fmt.fmt.pix.height = HEIGHT;
    fmt.fmt.pix.pixelformat = V4L2_PIX_FMT_YUYV;
    fmt.fmt.pix.field = V4L2_FIELD_NONE;

    if (ioctl(fd, VIDIOC_S_FMT, &fmt) < 0) {
        perror("VIDIOC_S_FMT");
        return -1;
    }
    return 0;
}

/* 3. Initialize MMAP */
int init_mmap()
{
    struct v4l2_requestbuffers req;
    struct v4l2_buffer buf;

    memset(&req, 0, sizeof(req));
    req.count = 1;
    req.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    req.memory = V4L2_MEMORY_MMAP;

    if (ioctl(fd, VIDIOC_REQBUFS, &req) < 0) {
        perror("VIDIOC_REQBUFS");
        return -1;
    }

    buffers = calloc(req.count, sizeof(*buffers));

    memset(&buf, 0, sizeof(buf));
    buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    buf.memory = V4L2_MEMORY_MMAP;
    buf.index = 0;

    if (ioctl(fd, VIDIOC_QUERYBUF, &buf) < 0) {
        perror("VIDIOC_QUERYBUF");
        return -1;
    }

    buffers[0].length = buf.length;
    buffers[0].start = mmap(NULL, buf.length,
                            PROT_READ | PROT_WRITE,
                            MAP_SHARED,
                            fd, buf.m.offset);

    if (buffers[0].start == MAP_FAILED) {
        perror("mmap");
        return -1;
    }

    if (ioctl(fd, VIDIOC_QBUF, &buf) < 0) {
        perror("VIDIOC_QBUF");
        return -1;
    }

    return 0;
}

/* 4. Start streaming */
int start_streaming()
{
    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;

    if (ioctl(fd, VIDIOC_STREAMON, &type) < 0) {
        perror("VIDIOC_STREAMON");
        return -1;
    }
    return 0;
}

/* 5. Capture one frame */
int capture_frame()
{
    struct v4l2_buffer buf;
    memset(&buf, 0, sizeof(buf));

    buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    buf.memory = V4L2_MEMORY_MMAP;

    if (ioctl(fd, VIDIOC_DQBUF, &buf) < 0) {
        perror("VIDIOC_DQBUF");
        return -1;
    }

    FILE *fp = fopen("frame.yuyv", "wb");
    fwrite(buffers[0].start, buf.bytesused, 1, fp);
    fclose(fp);

    printf("Captured one frame: %d bytes\n", buf.bytesused);

    return 0;
}

/* 6. Stop streaming */
void stop_streaming()
{
    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    ioctl(fd, VIDIOC_STREAMOFF, &type);
}

/* 7. Cleanup */
void cleanup()
{
    munmap(buffers[0].start, buffers[0].length);
    free(buffers);
    close(fd);
}

int main()
{
    if (open_device() < 0) return 1;
    if (set_format() < 0) return 1;
    if (init_mmap() < 0) return 1;
    if (start_streaming() < 0) return 1;
    if (capture_frame() < 0) return 1;

    stop_streaming();
    cleanup();

    return 0;
}

