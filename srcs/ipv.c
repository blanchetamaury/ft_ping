/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ipv.c                                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: amaury <amaury@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/02 17:45:27 by amaury            #+#    #+#             */
/*   Updated: 2026/12/16 19:15:01 by amaury           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */


#include <ping.h>

static void	open_socket(t_ping *p, int family, int proto)
{
	struct timeval	timeout;
	int				on;

	timeout.tv_sec = 1;
	timeout.tv_usec = 0;
	on = 1;
	p->socket = socket(family, SOCK_RAW, proto);
	if (p->socket < 0)
	{
		perror("socket");
		free_all(p);
		exit(1);
	}
	if (setsockopt(p->socket, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0)
	{
		perror("setsockopt SO_RCVTIMEO");
		free_all(p);
		exit(1);
	}
	if (family == AF_INET6
		&& setsockopt(p->socket, IPPROTO_IPV6, IPV6_RECVHOPLIMIT, &on, sizeof(on)) < 0)
	{
		perror("setsockopt IPV6_RECVHOPLIMIT");
		free_all(p);
		exit(1);
	}
	if (p->debug
		&& setsockopt(p->socket, SOL_SOCKET, SO_DEBUG, &on, sizeof(on)) < 0)
	{
		perror("setsockopt SO_DEBUG");
		free_all(p);
		exit(1);
	}
	if (p->ttl_opt > 0)
	{
		if (family == AF_INET
			&& setsockopt(p->socket, IPPROTO_IP, IP_TTL, &p->ttl_opt, sizeof(p->ttl_opt)) < 0)
		{
			perror("setsockopt IP_TTL");
			free_all(p);
			exit(1);
		}
		if (family == AF_INET6
			&& setsockopt(p->socket, IPPROTO_IPV6, IPV6_UNICAST_HOPS, &p->ttl_opt, sizeof(p->ttl_opt)) < 0)
		{
			perror("setsockopt IPV6_UNICAST_HOPS");
			free_all(p);
			exit(1);
		}
	}
}

void	set_ipv(t_ping *p)
{
	void	*addr;
	int		family;
	int		proto;

	memset(p->dns, '\0', sizeof(p->dns));
	family = p->result->ai_family;
	if (family == AF_INET)
	{
		addr = &((struct sockaddr_in *)p->result->ai_addr)->sin_addr;
		proto = IPPROTO_ICMP;
	}
	else if (family == AF_INET6)
	{
		addr = &((struct sockaddr_in6 *)p->result->ai_addr)->sin6_addr;
		proto = IPPROTO_ICMPV6;
	}
	else
		return ;
	open_socket(p, family, proto);
	inet_ntop(family, addr, p->dns, sizeof(p->dns));
}