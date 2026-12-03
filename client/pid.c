/*
 * Copyright (c) 2025-2026 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#define _GNU_SOURCE
#include <stdio.h>
#include <math.h>
#include <time.h>

#include "pid.h"

static void * regulation_thread(void *);

struct pid_workspace * init_pid(struct heat_ps_workspace * heat_ps_ws, struct optris_workspace * optris_ws, long cycle_interval, float p, float i, float d, float ramp, float max_output_ramp, float max_ramp_delta, float max_temp) {
	struct pid_workspace * ws = malloc(sizeof(*ws));
	ws->heat_ps_ws = heat_ps_ws;
	ws->optris_ws = optris_ws;
	ws->cycle_interval = cycle_interval;
	ws->p = p;
	ws->i = i;
	ws->d = d;
	ws->target_temp = 0;
	ws->ramped_setpoint = 0;
	ws->ramp = ramp;
	ws->max_output_ramp = max_output_ramp;
	ws->max_ramp_delta = max_ramp_delta;
	ws->max_temp = max_temp;
	ws->thread_running = false;
	ws->exit = false;

	pdebug("pid: integral time: %.3f s, derivative time: %.3f s\n", p / i, d / p);

	int res;
	pthread_t thread;
	res = pthread_create(&thread, NULL, regulation_thread, (void *) ws);
	if (res < 0) return NULL;
	pthread_detach(thread);

	return ws;
}

void free_pid(struct pid_workspace * ws) {
	if (ws->thread_running) {
		ws->exit = true;
	} else {
		free(ws);
	}
	// actual free called by watchdog thread before exiting
}

void set_pid(struct pid_workspace * ws, float p, float i, float d) {
	ws->p = p;
	ws->i = i;
	ws->d = d;
}

void get_pid(struct pid_workspace * ws, float * p, float * i, float * d) {
	*p = ws->p;
	*i = ws->i;
	*d = ws->d;
}

void set_target_pid(struct pid_workspace * ws, float target_temp) {
	if (ws->max_temp >= 0) ws->target_temp = target_temp < ws->max_temp ? target_temp : ws->max_temp;
	else ws->target_temp = target_temp;
}

void get_target_pid(struct pid_workspace * ws, float * target_temp) {
	*target_temp = ws->target_temp;
}

void set_ramp_pid(struct pid_workspace * ws, float ramp) {
	ws->ramp = ramp;
}

void get_ramp_pid(struct pid_workspace * ws, float * ramp) {
	*ramp = ws->ramp;
}

void set_max_output_ramp_pid(struct pid_workspace * ws, float max_output_ramp) {
	ws->max_output_ramp = max_output_ramp;
}

void get_max_output_ramp_pid(struct pid_workspace * ws, float * max_output_ramp) {
	*max_output_ramp = ws->max_output_ramp;
}

void set_max_ramp_delta_pid(struct pid_workspace * ws, float max_ramp_delta) {
	ws->max_ramp_delta = max_ramp_delta;
}

void get_max_ramp_delta_pid(struct pid_workspace * ws, float * max_ramp_delta) {
	*max_ramp_delta = ws->max_ramp_delta;
}

static double timespec_to_double(const struct timespec * t) {
	return t->tv_sec + t->tv_nsec * 1e-9;
}

void * regulation_thread(void * workspace) {
	struct pid_workspace * ws = (struct pid_workspace *) workspace;
	int res;
	int attempts;
	ws->thread_running = true;
	float prev_error;
	double integral;

	// PID state
	prev_error = 0;
	integral = 0;

	struct timespec last_ts, now_ts;
	clock_gettime(CLOCK_MONOTONIC, &last_ts);

	while (true) {
		// check if requested to exit
		if (ws->exit) {
			ws->thread_running = false;
			free(ws);
			return NULL;
		}

		// compute elapsed time since last update
		clock_gettime(CLOCK_MONOTONIC, &now_ts);
		double dt = timespec_to_double(&now_ts) - timespec_to_double(&last_ts);
		if (dt <= 0) {
			nanosleep((const struct timespec[]) {{0, 1000000}}, NULL);
			continue;
		}
		if (ws->target_temp <= 0) {
			if (ws->ramped_setpoint > 0) {
				ws->ramped_setpoint = 0;
				set_voltage_heat_ps(ws->heat_ps_ws, 0);
			}
			last_ts = now_ts;
			nanosleep((const struct timespec[]) {{0, 500000000}}, NULL);
			continue;
		}
		//pdebug("pid: slept for %.6f s\n", dt);

		// update actual temperature
		float measured_temp;
		attempts = 0;
		res = -1;
		while (res < 0 && attempts < 5) {
			res = get_temp_optris(ws->optris_ws, &measured_temp);
			if (res < 0) attempts++;
		}
		if (res < 0 || measured_temp <= 0) {
			pdebug("pid: error: unable to read temperature. stopping regulation...\n");
			set_voltage_heat_ps(ws->heat_ps_ws, 0);
			ws->target_temp = 0;
			ws->ramped_setpoint = 0;
			prev_error = 0;
			continue;
		}

		// ramp the setpoint by ramp_rate * dt
		if (ws->ramped_setpoint <= 0) ws->ramped_setpoint = measured_temp;
		float delta_sp = ws->target_temp - ws->ramped_setpoint;
		float max_step = ws->ramp * dt;
		if (fabsf(ws->ramped_setpoint - measured_temp) < ws->max_ramp_delta) {
			if (fabsf(delta_sp) <= max_step) {
				ws->ramped_setpoint = ws->target_temp;
			} else {
				ws->ramped_setpoint += (delta_sp > 0 ? 1 : -1) * max_step;
			}
		}

		// PID computation
		float error = ws->ramped_setpoint - measured_temp;
		integral += error * dt;
		double derivative = (error - prev_error) / dt;
		float output = ws->p * error + ws->i * integral + ws->d * derivative;
		if (output < 0) {
			output = 0;
			integral = 0;
		}

		float actual_output;
		attempts = 0;
		res = -1;
		while (res < 0 && attempts < 5) {
			res = get_voltage_heat_ps(ws->heat_ps_ws, &actual_output);
			if (res < 0) attempts++;
		}
		if (res < 0) {
			pdebug("pid: error: unable to read actual output. stopping regulation...\n");
			set_voltage_heat_ps(ws->heat_ps_ws, 0);
			ws->target_temp = 0;
			ws->ramped_setpoint = 0;
			continue;
		}

		// limit output increase to max_output_ramp*dt
		float final_output = output;
		if (fabsf(output - actual_output) > ws->max_output_ramp * dt) {
			int sign = output - actual_output > 0 ? 1 : -1;
			final_output = actual_output + ws->max_output_ramp * dt * sign;
		}
		pdebug("pid: measured_temp %.2f, ramped_setpoint %.2f, delta_sp %.2f, max_step %.2f, output %.2f (p %.2f, i %.2f, d %.2f), actual_output %.2f, final_output %.2f, power %.2f\n", measured_temp, ws->ramped_setpoint, delta_sp, max_step, output, ws->p * error, ws->i * integral, ws->d * derivative, actual_output, final_output);

		// DEBUGGING
		float current;
		res = get_current_heat_ps(ws->heat_ps_ws, &current);
		if (res < 0) current = -1;
		float power = current * actual_output;
		struct timeval debugtime;
		gettimeofday(&debugtime, NULL);
		fprintf(stderr, "%ld.%06ld %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f heatlog\n", debugtime.tv_sec, debugtime.tv_usec, measured_temp, ws->ramped_setpoint, delta_sp, max_step, output, ws->p * error, ws->i * integral, ws->d * derivative, actual_output, final_output, current, power);

		// apply heater voltage
		attempts = 0;
		res = -1;
		while (res < 0 && attempts < 5) {
			res = set_voltage_heat_ps(ws->heat_ps_ws, final_output);
			if (res < 0) attempts++;
		}
		if (res < 0) {
			pdebug("pid: error: unable to set regulation output. stopping regulation...\n");
			set_voltage_heat_ps(ws->heat_ps_ws, 0);
			ws->target_temp = 0;
			ws->ramped_setpoint = 0;
			continue;
		}

		// save state for next cycle
		prev_error = error;
		last_ts = now_ts;

		// sleep until next nominal interval (accounts for blocking)
		struct timespec sleep_until;
		sleep_until.tv_sec = last_ts.tv_sec + ws->cycle_interval / 1000000000L;
		sleep_until.tv_nsec = last_ts.tv_nsec + ws->cycle_interval % 1000000000L;
		// normalize
		if (sleep_until.tv_nsec >= 1000000000L) {
			sleep_until.tv_sec++;
			sleep_until.tv_nsec -= 1000000000L;
		}

		clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &sleep_until, NULL);
	}

	return NULL;
}
