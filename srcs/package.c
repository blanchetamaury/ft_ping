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

void	package_send(t_ping *p, struct timeval start, struct timeval last, char *recv_buf, int bytesread)
{
	t_icmp	*reply;
	int		ip_header_len;

	if (bytesread < (int)sizeof(t_icmp))
		return ;

	if (p->result->ai_family == AF_INET6)
	{
		reply = (t_icmp *)recv_buf;
		p->param.ttl = 0;
	}
	else
	{
		if (bytesread < 20)
    		return;
		ip_header_len = (recv_buf[0] & 0x0F) * 4;
		if (ip_header_len < 20 ||
			ip_header_len + sizeof(t_icmp) > (long unsigned int)bytesread)
			return;
		reply = (t_icmp *)(recv_buf + ip_header_len);
		get_header(p, recv_buf);
	}

	if (reply->ident != htons(getpid()))
		return ;
	if (reply->type != (p->result->ai_family == AF_INET6 ? 129 : 0))
		return ;
	if (reply->seq != htons(p->param.icmp_seq))
		return ;

	p->param.received++;
	p->param.time = ((last.tv_sec - start.tv_sec) * 1000000.0 + (last.tv_usec - start.tv_usec)) / 1000.0;
	p->param.total_time += p->param.time;
	p->param.time_tab[p->param.icmp_seq - 1] = p->param.time;
	print_loop(p, p->package_size);
}

void	package_error(t_ping *p, struct timeval start, struct timeval last)
{
	p->param.time = ((last.tv_sec - start.tv_sec) * 1000000.0 + (last.tv_usec - start.tv_usec)) / 1000.0;
	p->param.time_tab[p->param.icmp_seq - 1] = -1;
	print_loop(p, 0);
}

uint16_t calculate_checksum(unsigned char* buffer, int bytes)
{
    uint32_t checksum = 0;
    unsigned char* end = buffer + bytes;

    if (bytes % 2 == 1) {
        end = buffer + bytes - 1;
        checksum += (*end) << 8;
    }

    while (buffer < end) {
		checksum += *(uint16_t *)buffer;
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
    hdr->ident = htons(getpid());
	hdr->seq = htons(p->param.icmp_seq);

	if (p->result->ai_family == AF_INET6)
        hdr->type = 128;
    else
    {
        hdr->type = 8;
		hdr->checksum = calculate_checksum((unsigned char *)p->package.all, p->package.all_size);
    }
}
