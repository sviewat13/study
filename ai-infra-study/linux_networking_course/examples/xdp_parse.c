#include <linux/bpf.h>
#include <linux/if_ether.h>
#include <bpf/bpf_helpers.h>
#include <bpf/bpf_endian.h>
struct { __uint(type,BPF_MAP_TYPE_PERCPU_ARRAY); __uint(max_entries,4); __type(key,__u32); __type(value,__u64); } protocols SEC(".maps");
SEC("xdp") int classify(struct xdp_md *ctx) {
    void *data=(void *)(long)ctx->data, *end=(void *)(long)ctx->data_end;
    struct ethhdr *eth=data; __u32 key=3;
    if ((void *)(eth+1)>end) return XDP_PASS;
    if(eth->h_proto==bpf_htons(ETH_P_IP)) key=0;
    else if(eth->h_proto==bpf_htons(ETH_P_IPV6)) key=1;
    else if(eth->h_proto==bpf_htons(ETH_P_ARP)) key=2;
    __u64 *v=bpf_map_lookup_elem(&protocols,&key); if(v) (*v)++;
    return XDP_PASS;
}
char LICENSE[] SEC("license")="GPL";
