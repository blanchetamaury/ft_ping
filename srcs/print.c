/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   print.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: amaury <amaury@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/01 19:58:07 by amaury            #+#    #+#             */
/*   Updated: 2026/12/18 02:30:00 by amaury           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <ping.h>

static double	ft_sqrt(double x)
{
	double	guess;

	if (x <= 0.0)
		return (0.0);
	guess = x;
	for (int i = 0; i < 32; i++)
		guess = 0.5 * (guess + x / guess);
	return (guess);
}

static const char	*icmp_error_label(int family, uint8_t type, uint8_t code)
{
	if (family == AF_INET6)
	{
		if (type == 1)
			return ("Destination unreachable");
		if (type == 3)
			return ("Time to live exceeded");
		return ("ICMPv6 error");
	}
	if (type == 11)
		return (code == 1 ? "Frag reassembly time exceeded" : "Time to live exceeded");
	if (type == 3)
	{
		if (code == 0)
			return ("Destination Net Unreachable");
		if (code == 1)
			return ("Destination Host Unreachable");
		if (code == 2)
			return ("Destination Protocol Unreachable");
		if (code == 3)
			return ("Destination Port Unreachable");
		if (code == 4)
			return ("Fragmentation needed");
		if (code == 5)
			return ("Source Route Failed");
		if (code == 13)
			return ("Communication prohibited by filter");
		return ("Destination Unreachable");
	}
	if (type == 4)
		return ("Source Quench");
	if (type == 5)
		return ("Redirect");
	if (type == 12)
		return ("Parameter Problem");
	return ("ICMP error");
}

void	print_header(t_ping *p)
{
	const char	*target = p->addr_name ? p->addr_name : p->dns;

	printf("PING %s (%s): %d data bytes", target, p->dns, p->package_size - 8);
	if (p->verbose == true)
		printf(", id 0x%04x = %u", (uint16_t)getpid(), (uint16_t)getpid());
	printf("\n");
}

void	print_loop(t_ping *p, int size)
{
	if (p->param.timestamp == true)
		printf("[%ld.%06ld] ", (long)p->param.start.tv_sec, (long)p->param.start.tv_usec);
	printf("%d bytes from %s: icmp_seq=%d ttl=%d time=%.3f ms\n",
		size, p->dns, p->param.icmp_seq - 1, p->param.ttl, p->param.time);
	if (p->sound == true)
		write(1, "\a", 1);
}

void	print_icmp_error(t_ping *p, const char *src_ip, int icmp_bytes,
			uint8_t type, uint8_t code, const unsigned char *orig_ip,
			int orig_ihl, const t_icmp *orig_icmp)
{
	char		src_buf[INET_ADDRSTRLEN];
	char		dst_buf[INET_ADDRSTRLEN];
	uint16_t	tot_len;
	uint16_t	ip_id;
	uint16_t	frag;
	uint16_t	cksum;

	if (p->param.timestamp == true)
		printf("[%ld.%06ld] ", (long)p->param.start.tv_sec, (long)p->param.start.tv_usec);
	printf("%d bytes from %s: %s\n", icmp_bytes, src_ip,
		icmp_error_label(p->result->ai_family, type, code));
	if (p->verbose == true && orig_ip != NULL && orig_icmp != NULL)
	{
		printf("IP Hdr Dump:\n");
		for (int i = 0; i < orig_ihl; i += 2)
		{
			if (i + 1 < orig_ihl)
				printf(" %02x%02x", orig_ip[i], orig_ip[i + 1]);
			else
				printf(" %02x", orig_ip[i]);
		}
		printf("\n");
		tot_len = (uint16_t)((orig_ip[2] << 8) | orig_ip[3]);
		ip_id = (uint16_t)((orig_ip[4] << 8) | orig_ip[5]);
		frag = (uint16_t)((orig_ip[6] << 8) | orig_ip[7]);
		cksum = (uint16_t)((orig_ip[10] << 8) | orig_ip[11]);
		inet_ntop(AF_INET, orig_ip + 12, src_buf, sizeof(src_buf));
		inet_ntop(AF_INET, orig_ip + 16, dst_buf, sizeof(dst_buf));
		printf("Vr HL TOS  Len   ID Flg  off TTL Pro  cks      Src      Dst     Data\n");
		printf(" %1x  %1x  %02x %04x %04x   %1x %04x  %02x  %02x %04x %s  %s\n",
			orig_ip[0] >> 4, orig_ip[0] & 0x0f, orig_ip[1], tot_len, ip_id,
			(frag >> 13) & 0x07, frag & 0x1fff, orig_ip[8], orig_ip[9], cksum,
			src_buf, dst_buf);
		printf("ICMP: type %u, code %u, size %d, id 0x%04x, seq 0x%04x\n",
			orig_icmp->type, orig_icmp->code, p->package_size,
			ntohs(orig_icmp->ident), ntohs(orig_icmp->seq));
	}
}

void	print_end(t_ping *p)
{
	double	sum_sq = 0.0;
	double	diff;
	double	loss;
	double	stddev;

	for (int i = 0; i < p->param.icmp_seq; i++) {
		if (p->param.time_tab[i] != -1) {
			diff = p->param.time_tab[i] - p->param.avg;
			sum_sq += diff * diff;
		}
	}
	loss = (p->param.icmp_seq > 0)
		? 100.0 * (p->param.icmp_seq - p->param.received) / (double)p->param.icmp_seq
		: 0.0;
	stddev = (p->param.received > 0) ? ft_sqrt(sum_sq / p->param.received) : 0.0;

	printf("--- %s ping statistics ---\n", p->addr_name);
	printf("%d packets transmitted, %d packets received, %.4g%% packet loss\n",
		p->param.icmp_seq, p->param.received, loss);
	if (p->param.received > 0)
		printf("round-trip min/avg/max/stddev = %.3f/%.3f/%.3f/%.3f ms\n",
			p->param.min_time, p->param.avg, p->param.max_time, stddev);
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
	fprintf(out, "\t-t, --ttl <ttl>    specify N as time-to-live\n");
	fprintf(out, "\t-V                 print version and exit\n");
	fprintf(out, "\t-v                 verbose output\n");
	fprintf(out, "\t-?                 print help and exit\n\n");
}