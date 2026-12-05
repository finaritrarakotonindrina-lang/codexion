/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongles.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: finarako <finarako@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/05 12:52:00 by finarako          #+#    #+#             */
/*   Updated: 2026/12/05 12:52:00 by finarako         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "all_struct.h"
#include "codexion.h"

static void	wait_cooldown(t_dongle *dongle, t_coder *coder, long now)
{
	struct timespec	ts;
	long			wait_ms;

	wait_ms = coder->config->dongle_cooldown
		- (now - dongle->last_released_time);
	if (wait_ms <= 0)
		wait_ms = 1;
	clock_gettime(CLOCK_REALTIME, &ts);
	ts.tv_sec += wait_ms / 1000;
	ts.tv_nsec += (wait_ms % 1000) * 1000000L;
	if (ts.tv_nsec >= 1000000000L)
	{
		ts.tv_sec += 1;
		ts.tv_nsec -= 1000000000L;
	}
	pthread_cond_timedwait(&dongle->cond, &dongle->mutex, &ts);
}

static int	try_take(t_dongle *dongle, t_coder *coder, int mode)
{
	long	time_now;

	time_now = get_current_time();
	if (!dongle->is_taken
		&& (coder->config->dongle_cooldown == 0
			|| (time_now - dongle->last_released_time
				>= coder->config->dongle_cooldown))
		&& has_highest_priority(dongle, coder))
	{
		if (mode != 0)
			dongle->is_taken = 1;
		remove_waiter(dongle, coder);
		pthread_mutex_unlock(&dongle->mutex);
		return (1);
	}
	return (0);
}

int	taker_dongle(t_dongle *dongle, t_coder *coder, int mode)
{
	long	time_now;

	if (get_stop(coder->config))
		return (0);
	pthread_mutex_lock(&dongle->mutex);
	add_waiter(dongle, coder);
	while (!get_stop(coder->config))
	{
		time_now = get_current_time();
		if (try_take(dongle, coder, mode))
			return (1);
		if (mode == 2)
		{
			pthread_mutex_unlock(&dongle->mutex);
			return (0);
		}
		if (dongle->is_taken || !has_highest_priority(dongle, coder))
			pthread_cond_wait(&dongle->cond, &dongle->mutex);
		else
			wait_cooldown(dongle, coder, time_now);
	}
	remove_waiter(dongle, coder);
	pthread_mutex_unlock(&dongle->mutex);
	return (0);
}

void	queue_waiter(t_dongle *dongle, t_coder *c, int add)
{
	pthread_mutex_lock(&dongle->mutex);
	if (add)
		add_waiter(dongle, c);
	else
	{
		remove_waiter(dongle, c);
		pthread_cond_broadcast(&dongle->cond);
	}
	pthread_mutex_unlock(&dongle->mutex);
}

