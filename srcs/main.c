/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: amaury <amaury@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/01 19:58:10 by amaury            #+#    #+#             */
/*   Updated: 2026/12/16 18:59:38 by amaury           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <ping.h>

extern int optind;
extern char *optarg;
volatile sig_atomic_t	g_verif = 1;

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
	if (getnameinfo(p->result->ai_addr, p->result->ai_addrlen, p->hbuf, sizeof(p->hbuf), NULL, 0, NI_NUMERICHOST) != 0)
		return (1);
	set_ipv(p);
	loop(p);
	return (0);
}

int	main(int argc, char **argv)
{
	t_ping	p;

	create_signal();
	init_ping(&p);
	init_package(&p);
	init_param(&p);
	parsing(&p, argv, argc);
	if (optind >= argc)
	{
		fprintf(stderr, "ft_ping: usage error: Destination address required\n");
		free_all(&p);
		exit(1);
	}
	if (check_addr(argv[optind], &p) == 1) {
		fprintf(stderr, "ping: %s: Nom ou service inconnu\n\n", argv[optind]);
		print_help(stderr);
		free_all(&p);
		exit(1);
	}
	print_end(&p);
	free_all(&p);
	return (0);
}
