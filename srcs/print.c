/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   print.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: amaury <amaury@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/01 19:58:07 by amaury            #+#    #+#             */
/*   Updated: 2026/12/11 18:56:16 by amaury           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <ping.h>

void	print_header(t_ping *p)
{
	printf("PING %s ", p->result->ai_canonname ? p->result->ai_canonname : p->addr_name);
	printf("(%s) ", p->dns);
	printf(" %d(%d) bytes of data\n", p->package_size - 8, p->package_size + 20);
}


void    print_loop(t_ping *p, int size)
{
	if (p->param.timestamp == true)
		printf("[%f] ", (p->param.start.tv_sec * 1000000.0 + p->param.start.tv_usec) / 1000.0);
    if (p->reverse == true)
		printf("%d bytes from %s: ", size, p->hbuf);
	else
		printf("%d bytes from %s: ", size, p->dns);
	
	printf("icmp_seq=%d ", p->param.icmp_seq);
	printf("ttl=%d ", p->param.ttl);
	
	if (p->param.time_tab[p->param.icmp_seq - 1] == -1)
		printf("time=timeout ms");
    else
		printf("time=%.2f ms", p->param.time);
	printf("\n");
	
	if (p->sound == true)
		write(1, "\a", 1);
}

void    print_end(t_ping *p)
{
	double		total_diff = 0.0;
	double		diff;
	double		mdev;

	for (int i = 0; i < p->param.icmp_seq; i++) {
		if (p->param.time_tab[i] != -1) {
			diff = p->param.time_tab[i] - p->param.avg;
			if (diff < 0)
				diff *= -1;
			total_diff += diff;
		}
	}
	mdev = (p->param.received > 0) ? (total_diff / p->param.received) : 0.0;

    printf("\n--- %s ping statistics ---\n", p->addr_name);
	if (p->param.icmp_seq == 0) {
		printf("%d packets transmitted, %d received, %d%% packet loss, time %.1fms\n", p->param.icmp_seq, p->param.received, 0, p->param.launch_time);
		printf("rtt min/avg/max/mdev = %.1f/%.1f/%.1f/%.1f ms\n", p->param.min_time, p->param.avg, p->param.max_time, 0.0);
	}
	else {
		printf("%d packets transmitted, %d received, %d%% packet loss, time %.1fms\n", p->param.icmp_seq, p->param.received, 100 - 100 * p->param.received / p->param.icmp_seq, p->param.launch_time);
		printf("rtt min/avg/max/mdev = %.1f/%.1f/%.1f/%.1f ms\n", p->param.min_time, p->param.avg, p->param.max_time, mdev);
	}
}

void print_help(FILE *out)
{
	fprintf(out, "Usage\n");
	fprintf(out, "\tping [options] <destination>\n\n");
	fprintf(out, "Options:\n");
	fprintf(out, "\t<destination>      DNS name or IP address\n");
	fprintf(out, "\t-a                 use audible ping\n");
	fprintf(out, "\t-A                 use adaptive ping\n");
	fprintf(out, "\t-c <count>         stop after <count> replies\n");
	fprintf(out, "\t-D                 print timestamps\n");
	fprintf(out, "\t-d                 use SO_DEBUG socket option\n");
	fprintf(out, "\t-h                 print help and exit\n");
	fprintf(out, "\t-s <size>          use <size> as number of data bytes to be sent\n");
	fprintf(out, "\t-V                 print version and exit\n");
	fprintf(out, "\t-v                 verbose output\n");
	fprintf(out, "\t-?                 print help and exit\n\n");
}