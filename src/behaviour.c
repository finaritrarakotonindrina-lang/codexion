/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   behaviour.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: finarako <finarako@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/12 20:05:40 by finarako          #+#    #+#             */
/*   Updated: 2026/12/05 12:52:00 by finarako         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "all_struct.h"
#include "codexion.h"

void	is_release(t_coder *c)
{
	long	refactor;

	set_last_compile(c, get_current_time());
	action_log(c->config, c->id, "is compiling");
	ft_usleep(c->config->time_to_compile, c->config);
	inc_nbr_compile(c);
	if (all_coders_done(c->config->coders))
		set_stop(c->config, 1);
	if (!get_stop(c->config))
		action_log(c->config, c->id, "is debugging");
	releaser_dongle(c->second_dongle, 1);
	releaser_dongle(c->first_dongle, 1);
	if (get_stop(c->config))
		return ;
	ft_usleep(c->config->time_to_debug, c->config);
	if (get_stop(c->config))
		return ;
	action_log(c->config, c->id, "is refactoring");
	refactor = c->config->time_to_refactor;
	if (refactor > 0)
		ft_usleep(refactor, c->config);
}

static void	*single_coder(t_coder *c)
{
	taker_dongle(c->first_dongle, c, 1);
	action_log(c->config, c->id, "has taken a dongle");
	while (!get_stop(c->config))
		usleep(1000);
	return (releaser_dongle(c->first_dongle, 1), NULL);
}

static int	take_pair(t_coder *c)
{
	queue_waiter(c->second_dongle, c, 1);
	if (!taker_dongle(c->first_dongle, c, 1))
		return (0);
	if (!taker_dongle(c->second_dongle, c, 2))
	{
		queue_waiter(c->first_dongle, c, 1);
		releaser_dongle(c->first_dongle, 0);
		taker_dongle(c->second_dongle, c, 0);
		return (2);
	}
	return (1);
}

void	*coder_behaviour(void *args)
{
	t_coder	*c;
	int		status;

	c = (t_coder *)args;
	if (c->config->num_coders == 1)
		return (single_coder(c));
	if (c->id % 2 == 0)
		usleep(1000);
	c->request_time = get_current_time();
	while (!get_stop(c->config))
	{
		status = take_pair(c);
		if (status == 0)
			break ;
		if (status == 2)
			continue ;
		action_log(c->config, c->id, "has taken a dongle");
		action_log(c->config, c->id, "has taken a dongle");
		is_release(c);
		c->request_time = get_current_time();
	}
	queue_waiter(c->first_dongle, c, 0);
	return (queue_waiter(c->second_dongle, c, 0), NULL);
}
