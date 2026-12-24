#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <linux/netlink.h>

#define NETLINK_USER 31
#define MAX_PAYLOAD 1024

struct packet {
    struct nlmsghdr header;
    char data[MAX_PAYLOAD];
};

static int exchange(int fd, const char *text, size_t len)
{
    struct sockaddr_nl src = {0};
    struct sockaddr_nl dest = {0};
    struct packet packet = {0};
    struct iovec iov = {0};
    struct msghdr msg = {0};
    struct timeval timeout = { .tv_sec = 3 };
    ssize_t received;

    src.nl_family = AF_NETLINK;
    if (bind(fd, (struct sockaddr *)&src, sizeof(src)) < 0) {
        perror("bind");
        return 1;
    }

    if (setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {
        perror("setsockopt");
        return 1;
    }

    dest.nl_family = AF_NETLINK;
    dest.nl_pid = 0;
    packet.header.nlmsg_len = NLMSG_LENGTH(len);
    packet.header.nlmsg_type = NLMSG_MIN_TYPE;
    packet.header.nlmsg_flags = NLM_F_REQUEST;
    packet.header.nlmsg_seq = 1;
    memcpy(packet.data, text, len);

    iov.iov_base = &packet;
    iov.iov_len = packet.header.nlmsg_len;
    msg.msg_name = &dest;
    msg.msg_namelen = sizeof(dest);
    msg.msg_iov = &iov;
    msg.msg_iovlen = 1;

    if (sendmsg(fd, &msg, 0) < 0) {
        perror("sendmsg");
        return 1;
    }
    printf("Sent: %s\n", text);

    memset(&packet, 0, sizeof(packet));
    iov.iov_len = sizeof(packet);
    msg.msg_name = &src;
    msg.msg_namelen = sizeof(src);
    received = recvmsg(fd, &msg, 0);
    if (received < 0) {
        perror("recvmsg");
        return 1;
    }

    if (src.nl_pid != 0 || !NLMSG_OK(&packet.header, received) ||
        packet.header.nlmsg_type != NLMSG_MIN_TYPE ||
        packet.header.nlmsg_seq != 1 ||
        packet.header.nlmsg_len != NLMSG_LENGTH(len) ||
        memcmp(packet.data, text, len) != 0) {
        fprintf(stderr, "Invalid Netlink reply\n");
        return 1;
    }

    printf("Received from kernel: %.*s\n", (int)len, packet.data);
    return 0;
}

int main(int argc, char *argv[])
{
    const char *text = "Hello";
    size_t len;
    int fd;
    int result;

    if (argc > 2) {
        fprintf(stderr, "Usage: %s [message]\n", argv[0]);
        return 1;
    }
    if (argc == 2)
        text = argv[1];

    len = strlen(text);
    if (len == 0 || len > MAX_PAYLOAD) {
        fprintf(stderr, "Message must contain 1 to %d bytes\n", MAX_PAYLOAD);
        return 1;
    }

    fd = socket(AF_NETLINK, SOCK_RAW, NETLINK_USER);
    if (fd < 0) {
        perror("socket");
        return 1;
    }

    result = exchange(fd, text, len);
    close(fd);
    return result;
}
