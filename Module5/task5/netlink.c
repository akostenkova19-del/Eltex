#include <linux/module.h>
#include <linux/init.h>
#include <linux/skbuff.h>
#include <net/netlink.h>
#include <net/net_namespace.h>
#include <net/sock.h>

#define NETLINK_USER 31
#define MAX_PAYLOAD 1024

static struct sock *nl_sk;

static void hello_nl_recv_msg(struct sk_buff *skb)
{
    struct nlmsghdr *nlh;
    struct nlmsghdr *reply;
    struct sk_buff *skb_out;
    u32 portid;
    int len;
    int ret;

    nlh = nlmsg_hdr(skb);
    if (!nlmsg_ok(nlh, skb->len))
        return;

    if (nlh->nlmsg_type != NLMSG_MIN_TYPE || !(nlh->nlmsg_flags & NLM_F_REQUEST))
        return;

    len = nlmsg_len(nlh);
    if (len <= 0 || len > MAX_PAYLOAD)
        return;

    portid = NETLINK_CB(skb).portid;
    if (!portid)
        return;

    skb_out = nlmsg_new(len, GFP_KERNEL);
    if (!skb_out) {
        pr_err("netlink: failed to send message\n");
        return;
    }

    reply = nlmsg_put(skb_out, 0, nlh->nlmsg_seq, NLMSG_MIN_TYPE, len, 0);
    if (!reply) {
        kfree_skb(skb_out);
        return;
    }

    memcpy(nlmsg_data(reply), nlmsg_data(nlh), len);
    ret = nlmsg_unicast(nl_sk, skb_out, portid);
    if (ret < 0)
        pr_warn("netlink: send failed (%d)\n", ret);
}

static struct netlink_kernel_cfg cfg = {
    .input = hello_nl_recv_msg,
};

static int __init hello_init(void)
{
    nl_sk = netlink_kernel_create(&init_net, NETLINK_USER, &cfg);
    if (!nl_sk) {
        pr_err("netlink: cannot create protocol %d\n", NETLINK_USER);
        return -ENODEV;
    }

    pr_info("netlink: loaded, protocol %d\n", NETLINK_USER);
    return 0;
}

static void __exit hello_exit(void)
{
    netlink_kernel_release(nl_sk);
    pr_info("netlink: unloaded\n");
}

module_init(hello_init);
module_exit(hello_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Alexandra Kostenkova");
MODULE_DESCRIPTION("Netlink echo for userspace");
