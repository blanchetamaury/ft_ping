/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   loop.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: amaury <amaury@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/01 19:58:10 by amaury            #+#    #+#             */
/*   Updated: 2026/12/16 19:00:20 by amaury           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <ping.h>

static void	resize_time_tab(t_ping *p)
{
	double	*new;

	new = calloc(p->param.size_tab * 2, sizeof(double));
	if (new == NULL) {
		fprintf(stderr, "ft_ping: Error memory allocation\n");
		free_all(p);
		exit(1);
	}
	for (int i = 0; i < p->param.size_tab; i++) {
		new[i] = p->param.time_tab[i];
	}
	free(p->param.time_tab);
	p->param.time_tab = new;
	p->param.size_tab *= 2;
}

static int	recv_reply(t_ping *p, char *recv_buf, size_t buf_len, int *hoplimit)
{
	struct msghdr	msg;
	struct iovec	iov;
	struct cmsghdr	*cmsg;
	union {
		char			buf[CMSG_SPACE(sizeof(int))];
		struct cmsghdr	align;
	}				cmsg_u;
	ssize_t			bytesread;

	*hoplimit = 0;
	memset(&msg, 0, sizeof(msg));
	iov.iov_base = recv_buf;
	iov.iov_len = buf_len;
	msg.msg_iov = &iov;
	msg.msg_iovlen = 1;
	msg.msg_control = cmsg_u.buf;
	msg.msg_controllen = sizeof(cmsg_u.buf);
	bytesread = recvmsg(p->socket, &msg, 0);
	if (bytesread > 0 && p->result->ai_family == AF_INET6)
	{
		for (cmsg = CMSG_FIRSTHDR(&msg); cmsg != NULL; cmsg = CMSG_NXTHDR(&msg, cmsg))
		{
			if (cmsg->cmsg_level == IPPROTO_IPV6 && cmsg->cmsg_type == IPV6_HOPLIMIT
				&& cmsg->cmsg_len >= CMSG_LEN(sizeof(int)))
			{
				memcpy(hoplimit, CMSG_DATA(cmsg), sizeof(*hoplimit));
				break ;
			}
		}
	}
	return ((int)bytesread);
}

int	loop(t_ping *p)
{
	struct timeval	last;
	struct timeval	first;
	int				bytesread;
	int				hoplimit;
	double			elapsed_ms;

	create_package(p);
	print_header(p);

	gettimeofday(&first, NULL);
	char *recv_buf = malloc(p->package_size + 60);
	if (recv_buf == NULL) {
		perror("malloc");
		free_all(p);
		exit(1);
	}

	while (g_verif)
	{
		if (p->param.limit_icmp_seq != -1 && p->param.limit_icmp_seq <= p->param.icmp_seq) {
			free(recv_buf);
			return (1);
		}
		p->param.icmp_seq++;
		if (p->param.icmp_seq > p->param.size_tab)
			resize_time_tab(p);
		build_icmp_packet(p);

		gettimeofday(&p->param.start, NULL);
		if (sendto(p->socket, p->package.all, p->package.all_size, 0, p->result->ai_addr, p->result->ai_addrlen) < 0)
		{
			perror("sendto");
			gettimeofday(&last, NULL);
			p->param.launch_time = ((last.tv_sec - first.tv_sec) * 1000000.0 + (last.tv_usec - first.tv_usec)) / 1000.0;
			package_error(p, p->param.start, last);
			if (g_verif && p->wait == true && (p->param.limit_icmp_seq == -1 || p->param.icmp_seq < p->param.limit_icmp_seq))
				usleep(USLEEP_ONE_SEC);
			continue ;
		}

		while (g_verif)
		{
			bytesread = recv_reply(p, recv_buf, p->package_size + 60, &hoplimit);
			gettimeofday(&last, NULL);
			p->param.launch_time = ((last.tv_sec - first.tv_sec) * 1000000.0 + (last.tv_usec - first.tv_usec)) / 1000.0;

			if (bytesread <= 0) {
				if (g_verif)
					package_error(p, p->param.start, last);
				else
					p->param.time_tab[p->param.icmp_seq - 1] = -1;
				break ;
			}
			if (package_send(p, p->param.start, last, recv_buf, bytesread, hoplimit)) {
				set_stats_time(p);
				break ;
			}
			elapsed_ms = ((last.tv_sec - p->param.start.tv_sec) * 1000000.0 + (last.tv_usec - p->param.start.tv_usec)) / 1000.0;
			if (elapsed_ms >= 1000.0) {
				package_error(p, p->param.start, last);
				break ;
			}
		}
		if (g_verif && p->wait == true && (p->param.limit_icmp_seq == -1 || p->param.icmp_seq < p->param.limit_icmp_seq))
			usleep(USLEEP_ONE_SEC);
	}
	free(recv_buf);
	return (0);
}