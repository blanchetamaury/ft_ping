/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ipv.c                                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: amaury <amaury@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/02 17:45:27 by amaury            #+#    #+#             */
/*   Updated: 2026/12/16 18:54:50 by amaury           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */


#include <ping.h>

static void *set_ipv6(t_ping *p) {
	struct in6_addr		tmp6;
	struct sockaddr_in6	*ipv6;
	void				*addr;
	struct timeval		timeout;
	int					debug_on = 1;
	int					hoplimit_on = 1;


	timeout.tv_sec = 1;
	timeout.tv_usec = 0;
	ipv6 = (struct sockaddr_in6 *)p->result->ai_addr;
	addr = &ipv6->sin6_addr;
	p->socket = socket(AF_INET6, SOCK_RAW, IPPROTO_ICMPV6);
	if (p->socket < 0) {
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
	if (setsockopt(p->socket, IPPROTO_IPV6, IPV6_RECVHOPLIMIT, &hoplimit_on, sizeof(hoplimit_on)) < 0)
	{
		perror("setsockopt IPV6_RECVHOPLIMIT");
		free_all(p);
		exit(1);
	}
	if (p->debug && setsockopt(p->socket, SOL_SOCKET, SO_DEBUG, &debug_on, sizeof(debug_on)) < 0)
	{
		perror("setsockopt SO_DEBUG");
		free_all(p);
		exit(1);
	}
	if (inet_pton(AF_INET6, p->addr_name, &tmp6) == 1)
		p->reverse = false;
	else
		p->reverse = true;
	
	return addr;
}

static void *set_ipv4(t_ping *p) {
	struct in6_addr		tmp4;
	struct sockaddr_in	*ipv4;
	struct timeval		timeout;
	void				*addr;
	int					debug_on = 1;

	ipv4 = (struct sockaddr_in *)p->result->ai_addr;
	addr = &ipv4->sin_addr;
	p->socket = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);
	if (p->socket < 0) {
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
	if (p->debug && setsockopt(p->socket, SOL_SOCKET, SO_DEBUG, &debug_on, sizeof(debug_on)) < 0)
	{
		perror("setsockopt SO_DEBUG");
		free_all(p);
		exit(1);
	}
	if (inet_pton(AF_INET, p->addr_name, &tmp4) == 1)
		p->reverse = false;
	else
		p->reverse = true;
	
	return addr;
}

void	set_ipv(t_ping *p)
{
	void				*addr;

	memset(p->dns, '\0', sizeof(p->dns));
	if (p->result->ai_family == AF_INET)
		addr = set_ipv4(p);
	else if (p->result->ai_family == AF_INET6)
		addr = set_ipv6(p);	
	else
		return ;

	if (p->verbose == true)
	{
		const char *family_str = (p->result->ai_family == AF_INET6) ? "AF_INET6" : "AF_INET";
		const char *canon = p->result->ai_canonname ? p->result->ai_canonname : p->addr_name;
		printf("ft_ping: sock.fd: %d (socktype: SOCK_RAW), hints.ai_family: AF_UNSPEC\n\n", p->socket);
		printf("ai->ai_family: %s, ai->ai_canonname: '%s'\n", family_str, canon);
	}

	inet_ntop(p->result->ai_family, addr, p->dns, sizeof(p->dns));
}