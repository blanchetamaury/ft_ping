/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   utils.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: amaury <amaury@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/01 19:58:10 by amaury            #+#    #+#             */
/*   Updated: 2026/12/16 18:55:56 by amaury           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <ping.h>

void	free_all(t_ping *p)
{
	if (p->socket >= 0) {
		close(p->socket);
		p->socket = -1;
	}
	free(p->package.all);
	p->package.all = NULL;
	free(p->param.time_tab);
	p->param.time_tab = NULL;
	if (p->result != NULL) {
		freeaddrinfo(p->result);
		p->result = NULL;
	}
}

void    set_stats_time(t_ping *p)
{
	if (p->param.max_time < p->param.time)
		p->param.max_time = p->param.time;
	if (p->param.received == 1 || p->param.min_time > p->param.time)
		p->param.min_time = p->param.time;
	p->param.avg = p->param.total_time / p->param.received;
}