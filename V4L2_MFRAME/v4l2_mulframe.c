#define _GNU_SOURCE

/* Standard headers */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

/* System / V4L2 headers */
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <linux/videodev2.h>

/* Camera device and frame configuration */
#define DEVICE "/dev/video0"
#define WIDTH  640
#define HEIGHT 480

/* Buffer and capture configuration */
#define BUFFER_COUNT   4    // Number of MMAP buffers
#define DROP_FRAMES    5    // Initial frames to drop (auto-exposure settle)
#define CAPTURE_FRAMES 10   // Number of frames to capture

/* Structure to store mapped buffer info */
struct buffer {
    void   *start;   // Start address of mapped buffer
    size_t  length;  // Length of buffer
};

/* Global file descriptor and buffers */
static int fd;
static struct buffer buffers[BUFFER_COUNT];

/* -------------------------------------------------- */
/* Open V4L2 video device */

int open_device(const char *dev)
{
    int fd = open(dev, O_RDWR);
    if (fd < 0) {
        perror("open");
    }
    return fd;
}

/* -------------------------------------------------- */
/* Set video format (resolution, pixel format) */

int set_format(int fd)
{
    struct v4l2_format fmt = {0};

    fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    fmt.fmt.pix.width       = WIDTH;
    fmt.fmt.pix.height      = HEIGHT;
    fmt.fmt.pix.pixelformat = V4L2_PIX_FMT_YUYV; // YUV422 format
    fmt.fmt.pix.field       = V4L2_FIELD_NONE;

    if (ioctl(fd, VIDIOC_S_FMT, &fmt) < 0) {
        perror("VIDIOC_S_FMT");
        return -1;
    }
    return 0;
}

/* -------------------------------------------------- */
/* Request MMAP buffers from the driver */

int request_buffers(int fd)
{
    struct v4l2_requestbuffers req = {0};

    req.count  = BUFFER_COUNT;
    req.type   = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    req.memory = V4L2_MEMORY_MMAP;

    if (ioctl(fd, VIDIOC_REQBUFS, &req) < 0) {
        perror("VIDIOC_REQBUFS");
        return -1;
    }
    return 0;
}

/* -------------------------------------------------- */
/* Map kernel buffers to user space and queue them */

int map_and_queue_buffers(int fd)
{
    for (int i = 0; i < BUFFER_COUNT; i++) {
        struct v4l2_buffer buf = {0};

        buf.type   = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        buf.memory = V4L2_MEMORY_MMAP;
        buf.index  = i;

        /* Query buffer info */
        if (ioctl(fd, VIDIOC_QUERYBUF, &buf) < 0) {
            perror("VIDIOC_QUERYBUF");
            return -1;
        }

        /* Memory-map the buffer */
        buffers[i].length = buf.length;
        buffers[i].start  = mmap(NULL, buf.length,
                                 PROT_READ | PROT_WRITE,
                                 MAP_SHARED,
                                 fd, buf.m.offset);

        if (buffers[i].start == MAP_FAILED) {
            perror("mmap");
            return -1;
        }

        /* Queue buffer to driver */
        if (ioctl(fd, VIDIOC_QBUF, &buf) < 0) {
            perror("VIDIOC_QBUF");
            return -1;
        }
    }
    return 0;
}

/* -------------------------------------------------- */
/* Start video streaming */

int start_streaming(int fd)
{
    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;

    if (ioctl(fd, VIDIOC_STREAMON, &type) < 0) {
        perror("VIDIOC_STREAMON");
        return -1;
    }
    return 0;
}

/* -------------------------------------------------- */
/* Drop initial frames to allow camera auto settings to stabilize */

void drop_frames(int fd, int count)
{
    struct v4l2_buffer buf;

    for (int i = 0; i < count; i++) {
        memset(&buf, 0, sizeof(buf));
        buf.type   = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        buf.memory = V4L2_MEMORY_MMAP;

        ioctl(fd, VIDIOC_DQBUF, &buf);
        ioctl(fd, VIDIOC_QBUF, &buf);
    }
}

/* -------------------------------------------------- */
/* Capture frames and save as raw YUYV files */

void capture_frames(int fd, int count)
{
    struct v4l2_buffer buf;

    for (int frame = 0; frame < count; frame++) {
        memset(&buf, 0, sizeof(buf));
        buf.type   = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        buf.memory = V4L2_MEMORY_MMAP;

        /* Dequeue filled buffer */
        if (ioctl(fd, VIDIOC_DQBUF, &buf) < 0) {
            perror("VIDIOC_DQBUF");
            break;
        }

        /* Save frame to file */
        char filename[64];
        snprintf(filename, sizeof(filename),
                 "frame_%03d.yuyv", frame);

        FILE *fp = fopen(filename, "wb");
        fwrite(buffers[buf.index].start,
               buf.bytesused, 1, fp);
        fclose(fp);

        printf("Saved %s (%d bytes)\n",
               filename, buf.bytesused);

        /* Re-queue buffer for reuse */
        ioctl(fd, VIDIOC_QBUF, &buf);
        usleep(1000000);
    }
}

/* -------------------------------------------------- */
/* Stop video streaming */

void stop_streaming(int fd)
{
    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    ioctl(fd, VIDIOC_STREAMOFF, &type);
}

/* -------------------------------------------------- */
/* Unmap buffers and close device */

void cleanup(int fd)
{
    for (int i = 0; i < BUFFER_COUNT; i++) {
        munmap(buffers[i].start, buffers[i].length);
    }
    close(fd);
}

/* -------------------------------------------------- */
/* Main application entry */

int main()
{
    /* Open camera device */
    fd = open_device(DEVICE);
    if (fd < 0)
        return 1;

    /* Configure camera */
    if (set_format(fd) < 0)
        return 1;

    /* Allocate and map buffers */
    if (request_buffers(fd) < 0)
        return 1;

    if (map_and_queue_buffers(fd) < 0)
        return 1;

    /* Start capture */
    if (start_streaming(fd) < 0)
        return 1;

    /* Discard initial unstable frames */
    drop_frames(fd, DROP_FRAMES);

    /* Capture and save frames */
    capture_frames(fd, CAPTURE_FRAMES);

    /* Stop and cleanup */
    stop_streaming(fd);
    cleanup(fd);

    return 0;
}

