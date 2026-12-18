/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   package.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: amaury <amaury@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/02 15:34:08 by amaury            #+#    #+#             */
/*   Updated: 2026/12/04 16:18:00 by amaury           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <ping.h>

void    get_header(t_ping *p, char *recv_buf)
{
	unsigned char *buf;

	buf = (unsigned char *)recv_buf;
	p->param.ttl = buf[8];
}

static int	handle_ipv4_packet(t_ping *p, struct timeval start, struct timeval last,
				char *recv_buf, int bytesread, const char *src_ip,
				uint16_t expected_id, uint16_t expected_seq)
{
	t_icmp			*reply;
	const t_icmp	*orig_icmp;
	int				ip_header_len;
	int				icmp_bytes;
	int				orig_off;
	int				orig_ihl;
	char			err_src[INET6_ADDRSTRLEN];

	if (bytesread < 20)
		return (0);
	ip_header_len = (recv_buf[0] & 0x0F) * 4;
	if (ip_header_len < 20
		|| ip_header_len + (int)sizeof(t_icmp) > bytesread)
		return (0);
	reply = (t_icmp *)(recv_buf + ip_header_len);
	icmp_bytes = bytesread - ip_header_len;

	if (reply->type == 0)
	{
		if (reply->ident != expected_id || reply->seq != expected_seq)
			return (0);
		get_header(p, recv_buf);
		p->param.received++;
		p->param.time = ((last.tv_sec - start.tv_sec) * 1000000.0
			+ (last.tv_usec - start.tv_usec)) / 1000.0;
		p->param.total_time += p->param.time;
		p->param.time_tab[p->param.icmp_seq - 1] = p->param.time;
		print_loop(p, icmp_bytes);
		return (1);
	}
	if (reply->type == 3 || reply->type == 4 || reply->type == 5
		|| reply->type == 11 || reply->type == 12)
	{
		orig_off = ip_header_len + (int)sizeof(t_icmp);
		if (orig_off + 20 > bytesread)
			return (0);
		orig_ihl = (recv_buf[orig_off] & 0x0F) * 4;
		if (orig_ihl < 20
			|| orig_off + orig_ihl + (int)sizeof(t_icmp) > bytesread)
			return (0);
		if ((unsigned char)recv_buf[orig_off + 9] != IPPROTO_ICMP)
			return (0);
		orig_icmp = (const t_icmp *)(recv_buf + orig_off + orig_ihl);
		if (orig_icmp->type != 8 || orig_icmp->ident != expected_id
			|| orig_icmp->seq != expected_seq)
			return (0);
		if (src_ip != NULL && src_ip[0] != '\0')
			snprintf(err_src, sizeof(err_src), "%s", src_ip);
		else
			inet_ntop(AF_INET, recv_buf + 12, err_src, sizeof(err_src));
		p->param.time_tab[p->param.icmp_seq - 1] = -1;
		print_icmp_error(p, err_src, icmp_bytes, reply->type, reply->code,
			(const unsigned char *)(recv_buf + orig_off), orig_ihl, orig_icmp);
		return (-1);
	}
	return (0);
}

static int	handle_ipv6_packet(t_ping *p, struct timeval start, struct timeval last,
				char *recv_buf, int bytesread, int hoplimit, const char *src_ip,
				uint16_t expected_id, uint16_t expected_seq)
{
	t_icmp			*reply;
	const t_icmp	*orig_icmp;
	const char		*err_src;

	reply = (t_icmp *)recv_buf;
	if (reply->type == 129)
	{
		if (reply->ident != expected_id || reply->seq != expected_seq)
			return (0);
		if (hoplimit >= 0 && hoplimit <= 255)
			p->param.ttl = (uint8_t)hoplimit;
		else
		{
			p->param.ttl = 0;
			if (p->verbose)
				fprintf(stderr, "ft_ping: warning: IPV6_HOPLIMIT ancillary data missing\n");
		}
		p->param.received++;
		p->param.time = ((last.tv_sec - start.tv_sec) * 1000000.0
			+ (last.tv_usec - start.tv_usec)) / 1000.0;
		p->param.total_time += p->param.time;
		p->param.time_tab[p->param.icmp_seq - 1] = p->param.time;
		print_loop(p, bytesread);
		return (1);
	}
	if (reply->type == 1 || reply->type == 3)
	{
		if (bytesread < (int)sizeof(t_icmp) + 40 + (int)sizeof(t_icmp))
			return (0);
		if ((unsigned char)recv_buf[(int)sizeof(t_icmp) + 6] != IPPROTO_ICMPV6)
			return (0);
		orig_icmp = (const t_icmp *)(recv_buf + sizeof(t_icmp) + 40);
		if (orig_icmp->type != 128 || orig_icmp->ident != expected_id
			|| orig_icmp->seq != expected_seq)
			return (0);
		err_src = (src_ip != NULL && src_ip[0] != '\0') ? src_ip : p->dns;
		p->param.time_tab[p->param.icmp_seq - 1] = -1;
		print_icmp_error(p, err_src, bytesread, reply->type, reply->code,
			NULL, 0, orig_icmp);
		return (-1);
	}
	return (0);
}

int	package_send(t_ping *p, struct timeval start, struct timeval last,
		char *recv_buf, int bytesread, int hoplimit, const char *src_ip)
{
	uint16_t	expected_id;
	uint16_t	expected_seq;

	if (bytesread < (int)sizeof(t_icmp))
		return (0);
	expected_id = htons((uint16_t)getpid());
	expected_seq = htons((uint16_t)(p->param.icmp_seq - 1));
	if (p->result->ai_family == AF_INET6)
		return (handle_ipv6_packet(p, start, last, recv_buf, bytesread,
				hoplimit, src_ip, expected_id, expected_seq));
	return (handle_ipv4_packet(p, start, last, recv_buf, bytesread,
			src_ip, expected_id, expected_seq));
}

void	package_error(t_ping *p)
{
	p->param.time_tab[p->param.icmp_seq - 1] = -1;
}

uint16_t calculate_checksum(unsigned char* buffer, int bytes)
{
    uint32_t checksum = 0;
    unsigned char* end = buffer + bytes;
    uint16_t word;

    if (bytes % 2 == 1) {
        end = buffer + bytes - 1;
        word = 0;
        memcpy(&word, end, 1);
        checksum += word;
    }

    while (buffer < end) {
        memcpy(&word, buffer, sizeof(word));
        checksum += word;
        buffer += 2;
    }

    uint32_t carray = checksum >> 16;
    while (carray) {
        checksum = (checksum & 0xffff) + carray;
        carray = checksum >> 16;
    }

    checksum = ~checksum;
    return checksum & 0xffff;
}

void build_icmp_packet(t_ping *p)
{
    t_icmp *hdr;

    hdr = (t_icmp *)p->package.all;
    hdr->code = 0;
    hdr->checksum = 0;
    hdr->ident = htons((uint16_t)getpid());
	hdr->seq = htons((uint16_t)(p->param.icmp_seq - 1));

	if (p->result->ai_family == AF_INET6)
        hdr->type = 128;
    else
    {
        hdr->type = 8;
		hdr->checksum = calculate_checksum((unsigned char *)p->package.all, p->package.all_size);
    }
}
