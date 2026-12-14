/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: amaury <amaury@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/01 19:58:10 by amaury            #+#    #+#             */
/*   Updated: 2026/12/12 19:31:39 by amaury           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <ping.h>

extern int optind;
extern char *optarg;

int	g_verif = 1;

void	free_all(t_ping *p)
{
	free(p->package.all);
	free(p->param.time_tab);
	freeaddrinfo(p->result);
}

void	set_ipv(t_ping *p)
{
	void				*addr;
	struct sockaddr_in	*ipv4;
	struct sockaddr_in6	*ipv6;
	struct timeval		timeout;
	struct sockaddr_in	tmp;
	int 				on = 0;

	timeout.tv_sec = 1;
	timeout.tv_usec = 0;
	memset(p->dns, '\0', sizeof(p->dns));
	if (p->debug)
		on  = 1;
	if (p->result->ai_family == AF_INET)
	{
		ipv4 = (struct sockaddr_in *)p->result->ai_addr;
		p->param.port = ntohs(ipv4->sin_port);
		addr = &ipv4->sin_addr;
		p->socket = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);
		if (p->socket < 0) {
			free_all(p);
			perror("socket");
			exit(1);
		}
		
		if (setsockopt(p->socket, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0)
		{
			perror("setsockopt SO_RCVTIMEO");
			exit(1);
		}
		if (p->debug && setsockopt(p->socket, SOL_SOCKET, SO_DEBUG, &on, sizeof(on)) < 0)
		{
			perror("setsockopt SO_DEBUG");
			exit(1);
		}
		if (inet_pton(AF_INET, p->addr_name, &tmp) == 1)
			p->reverse = false;
		else
			p->reverse = true;
	}
	else if (p->result->ai_family == AF_INET6)
	{
		ipv6 = (struct sockaddr_in6 *)p->result->ai_addr;
		addr = &ipv6->sin6_addr;
		p->param.port = ntohs(ipv6->sin6_port);
		p->socket = socket(AF_INET6, SOCK_RAW, IPPROTO_ICMPV6);
		if (p->socket < 0) {
			free_all(p);
			exit(1);
		}
		
		if (setsockopt(p->socket, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0)
		{
			perror("setsockopt SO_RCVTIMEO");
			exit(1);
		}
		if (setsockopt(p->socket, IPPROTO_IPV6, IPV6_RECVHOPLIMIT, &on, sizeof(on)) < 0 )
		{
			perror("setsockopt IPV6_RECVHOPLIMIT");
			exit(1);
		}
		if (p->debug && setsockopt(p->socket, SOL_SOCKET, SO_DEBUG, &on, sizeof(on)))
		{
			perror("setsockopt SO_DEBUG");
			exit(1);
		}
		
		if (inet_pton(AF_INET6, p->addr_name, &tmp) == 1)
			p->reverse = false;
		else
			p->reverse = true;

	}
	else
		return ;

	if (p->verbose == true)
	{
		printf("ft_ping: sock4.fd: 3 (socktype: SOCK_RAW), sock6.fd: 4 (socktype: SOCK_RAW), hints.ai_family: AF_UNSPEC\n\n");
		printf("ai->ai_family: AF_INET, ai->ai_canonname: '%s'\n", p->result->ai_canonname);
	}

	if (p->result != NULL)
		inet_ntop(p->result->ai_family, addr, p->dns, sizeof(p->dns));
}

void    set_stats_time(t_ping *p)
{
	if (p->param.max_time < p->param.time)
		p->param.max_time = p->param.time;
	if (p->param.min_time > p->param.time || p->param.min_time == 0)
		p->param.min_time = p->param.time;
	p->param.avg = p->param.total_time / p->param.icmp_seq;
}

void	resize_time_tab(t_ping *p)
{
	double	*new;

	new = calloc(p->param.size_tab * 2, sizeof(double));
	if (new == NULL) {
		printf("ft_ping Error memory allocation\n");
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

int	loop(t_ping *p)
{
	struct timeval	last;
	struct timeval	first;
	int				bytesread;

	create_package(p);
	print_header(p);
	
	gettimeofday(&first, NULL);
	char *recv_buf = malloc(p->package_size + 60);
	if (recv_buf == NULL) {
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
		
		sendto(p->socket, p->package.all, p->package.all_size, 0, p->result->ai_addr, p->result->ai_addrlen);
		gettimeofday(&p->param.start, NULL);
		
		bytesread = recvfrom(p->socket, recv_buf, p->package_size + 60, 0, NULL, NULL);
		gettimeofday(&last, NULL);
		p->param.lauch_time = ((last.tv_sec - first.tv_sec) * 1000000.0 + (last.tv_usec - first.tv_usec)) / 1000.0;
		
		if (bytesread > 0) {
			package_send(p, p->param.start, last, recv_buf, bytesread);
			set_stats_time(p);
		}
		else
			package_error(p, p->param.start, last);
		if (p->wait == true)
			usleep(USLEEP_ONE_SEC);
	}
	free(recv_buf);
	return (0);
}

int	check_addr(char *name, t_ping *p)
{
	struct addrinfo	hints;

	if (name == NULL)
		return (1);
	p->addr_name = name;
	memset(&hints, 0, sizeof(struct addrinfo));
	init_hints(&hints);
	if (getaddrinfo(p->addr_name, NULL, &hints, &p->result) != 0)
		return (1);
	getnameinfo(p->result->ai_addr, p->result->ai_addrlen, p->hbuf, sizeof(p->hbuf), NULL, 0, 0);
	set_ipv(p);
	loop(p);
	return (0);
}

int	main(int argc, char **argv)
{
	t_ping	p;

	if (argc <= 1)
	{
		dprintf(1, "ft_ping: usage error: Destination address required\n");
		exit(1);
	}
	create_signal();
	init_ping(&p);
	if (init_package(&p) == 1)
		return (1);
	init_param(&p);
	parsing(&p, argv, argc);
	if (optind >= argc)
	{
		dprintf(1, "ft_ping: usage error: Destination address required\n");
		free_all(&p);
		exit(1);
	}
	if (check_addr(argv[optind], &p) == 1) {
		printf("ping: %s: Nom ou service inconnu\n\n", argv[optind]);
		print_help();
		free_all(&p);
		exit(1);
	}
	print_end(&p);
	free_all(&p);
}
