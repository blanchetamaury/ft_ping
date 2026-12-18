/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   parsing.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: amaury <amaury@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/02 17:45:27 by amaury            #+#    #+#             */
/*   Updated: 2026/12/04 15:02:59 by amaury           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <ping.h>

static int	parse_bounded_arg(const char *arg, long min, long max, long *out)
{
	char	*endptr;
	long	val;

	if (arg == NULL || arg[0] == '\0')
		return (1);
	for (int i = 0; arg[i]; i++) {
		if (isdigit((unsigned char)arg[i]) == 0)
			return (1);
	}
	errno = 0;
	val = strtol(arg, &endptr, 10);
	if (errno == ERANGE || *endptr != '\0' || val < min || val > max)
		return (1);
	*out = val;
	return (0);
}

void	parsing(t_ping *p, char **argv, int argc)
{
	int						opt;
	long					val;
	static struct option	long_opts[] = {
		{"ttl", required_argument, NULL, 't'},
		{"help", no_argument, NULL, 'h'},
		{"version", no_argument, NULL, 'V'},
		{"verbose", no_argument, NULL, 'v'},
		{NULL, 0, NULL, 0}
	};

	while ((opt = getopt_long(argc, argv, ":?aAc:hVDds:t:v", long_opts, NULL)) != -1)
	{
		switch (opt)
		{
			case 'a':
				p->sound = true;
				break ;
			case 'A':
				p->wait = false;
				break ;
			case 'c':
				if (parse_bounded_arg(optarg, 0, INT_MAX, &val) == 0)
					p->param.limit_icmp_seq = (int)val;
				else {
					fprintf(stderr, "ft_ping: invalid argument: '%s'\n", optarg);
					free_all(p);
					exit(1);
				}
				break ;
			case 'h':
				print_help(stdout);
				free_all(p);
				exit(0);
			case '?':
				if (optopt == 0 && optind > 1 && strncmp(argv[optind - 1], "--", 2) == 0) {
					fprintf(stderr, "ft_ping: unrecognized option '%s'\n\n", argv[optind - 1]);
					print_help(stderr);
					free_all(p);
					exit(1);
				}
				if (optopt != 0 && optopt != '?') {
					fprintf(stderr, "ft_ping: invalid option -- '%c'\n\n", optopt);
					print_help(stderr);
					free_all(p);
					exit(1);
				}
				print_help(stdout);
				free_all(p);
				exit(0);
			case ':':
				if (optopt != 0)
					fprintf(stderr, "ft_ping: option requires an argument -- '%c'\n\n", optopt);
				else if (optind > 1)
					fprintf(stderr, "ft_ping: option '%s' requires an argument\n\n", argv[optind - 1]);
				print_help(stderr);
				free_all(p);
				exit(1);
			case 'V':
				printf("ft_ping from amblanch v.20260402\n");
				free_all(p);
				exit(0);
			case 'v':
				p->verbose = true;
				break ;
			case 'D':
				p->param.timestamp = true;
				break ;
			case 'd':
				p->debug = true;
				break ;
			case 's':
				if (parse_bounded_arg(optarg, 0, 65507, &val) == 0)
					p->package_size = (int)val + 8;
				else {
					fprintf(stderr, "ft_ping: invalid argument: '%s'\n", optarg);
					free_all(p);
					exit(1);
				}
				break ;
			case 't':
				if (parse_bounded_arg(optarg, 1, 255, &val) == 0)
					p->ttl_opt = (int)val;
				else {
					fprintf(stderr, "ft_ping: invalid argument: '%s'\n", optarg);
					free_all(p);
					exit(1);
				}
				break ;
		}
	}
}
