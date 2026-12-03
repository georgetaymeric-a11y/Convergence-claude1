/*
 * Copyright (c) 2019-2026 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#include "motor.h"

static int get_pdo_value_motor(struct motor_workspace *, uint16_t, uint16_t, uint32_t *, int);
static int get_32b_pdo_value_motor(struct motor_workspace *, uint16_t, uint16_t, uint32_t *);
static int get_16b_pdo_value_motor(struct motor_workspace *, uint16_t, uint16_t, uint16_t *);
static int get_8b_pdo_value_motor(struct motor_workspace *, uint16_t, uint16_t, uint8_t *);

static int set_pdo_value_motor(struct motor_workspace *, uint16_t, uint16_t, uint32_t, int);
static int set_32b_pdo_value_motor(struct motor_workspace *, uint16_t, uint16_t, uint32_t);
static int set_16b_pdo_value_motor(struct motor_workspace *, uint16_t, uint16_t, uint16_t);
static int set_8b_pdo_value_motor(struct motor_workspace *, uint16_t, uint16_t, uint8_t);

static int start_nomutex(struct motor_workspace *);
static int stop_nomutex(struct motor_workspace *, bool, uint32_t);
static int reset_nomutex(struct motor_workspace *);
static int set_gear_ratio(struct motor_workspace *, uint32_t, uint32_t);
static int set_feed_constant(struct motor_workspace *, uint32_t, uint32_t);

static int new_setpoint_motor(struct motor_workspace *, bool);
static int set_and_check(struct motor_workspace *, uint16_t, uint16_t, uint16_t, uint16_t, uint16_t, uint16_t, uint32_t);
static void print_status(uint16_t);
static int wait_status_value(struct motor_workspace *, uint16_t, uint16_t, uint32_t);

struct motor_workspace * init_motor(const char * name, const char * ip_address) {
	int res;
	struct motor_workspace * ws = (struct motor_workspace *) malloc(sizeof(struct motor_workspace));
	memset(ws, 0, sizeof(struct motor_workspace));

	ws->name = strdup(name);

	ws->modbus_ws = init_modbus(name, TCP);
	res = new_modbus(ws->modbus_ws, ip_address);
	if (res < 0) {
		free_modbus(ws->modbus_ws);
		free(ws);
		return NULL;
	}
	connect_modbus(ws->modbus_ws);
	pthread_mutex_init(&ws->busy, NULL);
	pthread_mutex_init(&ws->pdo_busy, NULL);
	return ws;
}

int free_motor(struct motor_workspace * ws) {
	pthread_mutex_lock(&ws->busy);
	free_modbus(ws->modbus_ws);
	if (ws->thread_running) {
		ws->exit = true;
	} else {
		free(ws->name);
		free(ws);
	}
	pthread_mutex_unlock(&ws->busy);
	// actual free done in watchdog thread before exiting
	return 0;
}

int config_motor(struct motor_workspace * ws, enum pos_units_motor pos_units, enum vel_units_motor vel_units, uint32_t rated_current, uint32_t max_current, uint32_t max_velocity, bool closed_loop, bool brake, uint32_t gear_motor_revs, uint32_t gear_shaft_revs, uint32_t feed, uint32_t feed_shaft_revs) {
	// rated_current (mA)
	// max_current (mA)
	// velocity (velocity units)
	// accel (velocity units per second)
	// jerk (acceleration units per second)
	int res;

	pthread_mutex_lock(&ws->busy);

	res = reset_nomutex(ws);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -1;
	}

	pdebug("motor: %s: setting pole pairs to %d (0x2030)\n", ws->name, 0x00000032);
	res = set_32b_pdo_value_motor(ws, 0x2030, 0x00, 0x00000032);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -2;
	}

	pdebug("motor: %s: setting max current to %d mA, rated current %d mA\n", ws->name, max_current, rated_current);
	res = set_32b_pdo_value_motor(ws, 0x2031, 0x00, max_current);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -3;
	}
	res = set_32b_pdo_value_motor(ws, 0x6075, 0x00, rated_current);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -4;
	}
	res = set_16b_pdo_value_motor(ws, 0x6073, 0x00, 0x03E8); // 0x3E8 = 1000 = 100%
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -5;
	}
	if (closed_loop) {
		// I2t
		res = set_32b_pdo_value_motor(ws, 0x203B, 0x01, max_current);
		if (res < 0) {
			pthread_mutex_unlock(&ws->busy);
			return -6;
		}
		res = set_32b_pdo_value_motor(ws, 0x203B, 0x02, 0x00000064); //ms 0x64 = 100
		if (res < 0) {
			pthread_mutex_unlock(&ws->busy);
			return -7;
		}
	}

	if (closed_loop && !brake) {
		pdebug("motor: %s: setting closed-loop mode without brake (0x3202)\n", ws->name);
		res = set_32b_pdo_value_motor(ws, 0x3202, 0x00, 0x00000001);
		if (res < 0) {
			pthread_mutex_unlock(&ws->busy);
			return -8;
		}
	} else if (closed_loop && brake) {
		pdebug("motor: %s: setting closed-loop mode with brake (0x3202)\n", ws->name);
		res = set_32b_pdo_value_motor(ws, 0x3202, 0x00, 0x00000005);
		if (res < 0) {
			pthread_mutex_unlock(&ws->busy);
			return -9;
		}
	} else if (!closed_loop && !brake) {
		pdebug("motor: %s: setting open-loop mode without brake (0x3202)\n", ws->name);
		res = set_32b_pdo_value_motor(ws, 0x3202, 0x00, 0x00000008);
		if (res < 0) {
			pthread_mutex_unlock(&ws->busy);
			return -10;
		}
	} else if (!closed_loop && brake) {
		pdebug("motor: %s: setting open-loop mode with brake (0x3202)\n", ws->name);
		res = set_32b_pdo_value_motor(ws, 0x3202, 0x00, 0x0000000C);
		if (res < 0) {
			pthread_mutex_unlock(&ws->busy);
			return -11;
		}
	}

	res = set_gear_ratio(ws, gear_motor_revs, gear_shaft_revs);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -12;
	}

	res = set_feed_constant(ws, feed, feed_shaft_revs);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -13;
	}

	pdebug("motor: %s: setting encoder differential (0x2059)\n", ws->name);
	res = set_32b_pdo_value_motor(ws, 0x2059, 0x00, 0x00000000);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -14;
	}

	if (pos_units == mdeg) {
		pdebug("motor: %s: set position units to mdeg\n", ws->name);
		res = set_32b_pdo_value_motor(ws, 0x60A8, 0x00, 0xFD410000);
		if (res < 0) {
			pthread_mutex_unlock(&ws->busy);
			return -15;
		}
	} else {
		pdebug("motor: %s: set position units to um\n", ws->name);
		res = set_32b_pdo_value_motor(ws, 0x60A8, 0x00, 0xFA010000);
		if (res < 0) {
			pthread_mutex_unlock(&ws->busy);
			return -16;
		}
	}

	if (vel_units == mHz) {
		pdebug("motor: %s: set velocity units to mHz\n", ws->name);
		res = set_32b_pdo_value_motor(ws, 0x60A9, 0x00, 0xFDB40300);
		if (res < 0) {
			pthread_mutex_unlock(&ws->busy);
			return -17;
		}
	} else {
		pdebug("motor: %s: set velocity units to um/s\n", ws->name);
		res = set_32b_pdo_value_motor(ws, 0x60A9, 0x00, 0xFA010300);
		if (res < 0) {
			pthread_mutex_unlock(&ws->busy);
			return -18;
		}
	}

	pdebug("motor: %s: setting max velocity to %d (0x6080)\n", ws->name, max_velocity);
	res = set_32b_pdo_value_motor(ws, 0x6080, 0x00, max_velocity);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -19;
	}

	pdebug("motor: %s: setting quick stop state on limit switches (0x3701)\n", ws->name);
	res = set_16b_pdo_value_motor(ws, 0x3701, 0x00, 0x0006);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -20;
	}

	pdebug("motor: %s: setting other factors to 1 or 0\n", ws->name);
	// end velocity
	res = set_32b_pdo_value_motor(ws, 0x6082, 0x00, 0x00000000);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -21;
	}
	// velocity factor
	res = set_32b_pdo_value_motor(ws, 0x6096, 0x01, 0x00000001);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -22;
	}
	res = set_32b_pdo_value_motor(ws, 0x6096, 0x02, 0x00000001);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -23;
	}
	// jerk factor
	res = set_32b_pdo_value_motor(ws, 0x60A2, 0x01, 0x00000001);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -24;
	}
	res = set_32b_pdo_value_motor(ws, 0x60A2, 0x02, 0x00000001);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -25;
	}
	// dimension factor
	res = set_32b_pdo_value_motor(ws, 0x604C, 0x01, 0x00000001);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -26;
	}
	res = set_32b_pdo_value_motor(ws, 0x604C, 0x02, 0x00000001);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -27;
	}

	pthread_mutex_unlock(&ws->busy);
	return 0;
}

static int set_gear_ratio(struct motor_workspace * ws, uint32_t gear_ratio_1, uint32_t gear_ratio_2) {
	int res;
	pdebug("motor: %s: set gear ratio to %d:%d\n", ws->name, gear_ratio_1, gear_ratio_2);
	res = set_32b_pdo_value_motor(ws, 0x6091, 0x01, gear_ratio_1);
	if (res < 0) return -1;
	res = set_32b_pdo_value_motor(ws, 0x6091, 0x02, gear_ratio_2);
	if (res < 0) return -2;
	return 0;
}

int set_gear_ratio_motor(struct motor_workspace * ws, uint32_t gear_ratio_1, uint32_t gear_ratio_2) {
	int res;
	pthread_mutex_lock(&ws->busy);
	res = set_gear_ratio(ws, gear_ratio_1, gear_ratio_2);
	pthread_mutex_unlock(&ws->busy);
	return res;
}

int set_feedback_selection_motor(struct motor_workspace * ws, uint8_t feedback_nb, bool position, bool velocity, bool commutation) {
	uint8_t value8 = 0;
	if (feedback_nb<1 || feedback_nb>3) return -1;
	if (position) value8 |= 0x01;
	if (velocity) value8 |= 0x02;
	if (commutation) value8 |= 0x04;
	pdebug("motor: %s: setting feedback %d selection (0x3203) to %02x\n", ws->name, feedback_nb, value8);
	return set_8b_pdo_value_motor(ws, 0x3203, feedback_nb, value8);
}

int set_encoder_resolution_motor(struct motor_workspace * ws, uint32_t encoder_increments, uint32_t motor_revolutions) {
	int res;
	pthread_mutex_lock(&ws->busy);
	pdebug("motor: %s: setting encoder resolution (0x608F:1 and 0x608F:2) to %d:%d\n", ws->name, encoder_increments, motor_revolutions);
	res = set_32b_pdo_value_motor(ws, 0x608F, 0x01, encoder_increments);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -1;
	}
	res = set_32b_pdo_value_motor(ws, 0x608F, 0x02, motor_revolutions);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -2;
	}
	pthread_mutex_unlock(&ws->busy);
	return 0;
}

static int set_feed_constant(struct motor_workspace * ws, uint32_t feed, uint32_t shaft_revolutions) {
	int res;
	pdebug("motor: %s: setting feed constant to %d:%d\n", ws->name, feed, shaft_revolutions);
	res = set_32b_pdo_value_motor(ws, 0x6092, 0x01, feed);
	if (res < 0) return -1;
	res = set_32b_pdo_value_motor(ws, 0x6092, 0x02, shaft_revolutions);
	if (res < 0) return -2;
	return 0;
}

int set_feed_constant_motor(struct motor_workspace * ws, uint32_t feed, uint32_t shaft_revolutions) {
	int res;
	pthread_mutex_lock(&ws->busy);
	res = set_feed_constant(ws, feed, shaft_revolutions);
	pthread_mutex_unlock(&ws->busy);
	return res;
}

int config_special_function_digital_input_motor(struct motor_workspace * ws, uint8_t input_nb, bool inverted, bool volts24) {
	int res;
	uint32_t di_control;

	if (input_nb<1 || input_nb>3) {
		pdebug("motor: %s: wrong digital input number\n", ws->name);
		return 0;
	}

	input_nb -= 1; // reference inputs starting as 0

	pthread_mutex_lock(&ws->busy);

	pdebug("motor: %s: setting inverted to %s on digital input %d (0x3240:02)...\n", ws->name, inverted ? "ON" : "OFF", input_nb+1);
	res = get_32b_pdo_value_motor(ws, 0x3240, 0x02, &di_control);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -1;
	}
	di_control &= ~(0x00000001<<input_nb); //clear bit
	if (inverted) di_control |= 0x00000001<<input_nb; // set bit
	res = set_32b_pdo_value_motor(ws, 0x3240, 0x02, di_control);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -2;
	}

	pdebug("motor: %s: setting logic to %s for digital input %d (0x3240:06)...\n", ws->name, volts24 ? "24V" : "5V", input_nb+1);
	res = get_32b_pdo_value_motor(ws, 0x3240, 0x06, &di_control);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -3;
	}
	di_control &= ~(0x00000001<<input_nb); //clear bit
	if (volts24) di_control |= 0x00000001<<input_nb; // set bit
	res = set_32b_pdo_value_motor(ws, 0x3240, 0x06, di_control);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -4;
	}

	pdebug("motor: %s: enabling special function on digital input %d (0x3240:01)...\n", ws->name, input_nb+1);
	res = get_32b_pdo_value_motor(ws, 0x3240, 0x01, &di_control);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -5;
	}
	di_control |= 0x00000001<<input_nb; // set bit
	res = set_32b_pdo_value_motor(ws, 0x3240, 0x01, di_control);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -6;
	}

	pthread_mutex_unlock(&ws->busy);
	return 0;
}

int config_home_switch_motor(struct motor_workspace * ws, bool inverted, bool volts24) {
	return config_special_function_digital_input_motor(ws, 3, inverted, volts24);
}

int config_pos_limit_motor(struct motor_workspace * ws, bool inverted, bool volts24) {
	return config_special_function_digital_input_motor(ws, 2, inverted, volts24);
}

int config_neg_limit_motor(struct motor_workspace * ws, bool inverted, bool volts24) {
	return config_special_function_digital_input_motor(ws, 1, inverted, volts24);
}

int get_di_status_motor(struct motor_workspace * ws, uint32_t * di_status) {
	int res;
	res = get_32b_pdo_value_motor(ws, 0x60FD, 0x00, di_status);
	if (res < 0) return -1;
	pdebug("motor: %s: digital input status: 0x%08x " BYTES_TO_32_BINARY_PATTERN "\n", ws->name, *di_status, BYTES_TO_32_BINARY(*di_status));
	return 0;
}

int get_home_switch_status_motor(struct motor_workspace * ws) {
	int res;
	uint32_t di_status;
	res = get_di_status_motor(ws, &di_status);
	if (res < 0) return -1;
	pdebug("motor: %s: home switch (HS) (bit 2): %s\n", ws->name, di_status&0x00000004 ? "on": "off");
	pdebug("motor: %s: input 3 (HS) (bit 18): %s\n", ws->name, di_status&0x00040000 ? "on": "off");
	return 0;
}

int get_pos_limit_status_motor(struct motor_workspace * ws) {
	int res;
	uint32_t di_status;
	res = get_di_status_motor(ws, &di_status);
	if (res < 0) return -1;
	pdebug("motor: %s: pos limit (bit 1): %s\n", ws->name, di_status&0x00000002 ? "on": "off");
	pdebug("motor: %s: input 3 (HS) (bit 17): %s\n", ws->name, di_status&0x00020000 ? "on": "off");
	return 0;
}

int get_neg_limit_status_motor(struct motor_workspace * ws) {
	int res;
	uint32_t di_status;
	res = get_di_status_motor(ws, &di_status);
	if (res < 0) return -1;
	pdebug("motor: %s: neg limit (bit 0): %s\n", ws->name, di_status&0x00000001 ? "on": "off");
	pdebug("motor: %s: input 3 (HS) (bit 16): %s\n", ws->name, di_status&0x00010000 ? "on": "off");
	return 0;
}

int factory_settings_motor(struct motor_workspace * ws) {
	return set_32b_pdo_value_motor(ws, 0x1011, 0x01, 0x64616F6C);
}

int reboot_motor(struct motor_workspace * ws) {
	pdebug("motor: %s: rebooting motor (0x6040)\n", ws->name);
	return set_32b_pdo_value_motor(ws, 0x2800, 0x01, 0x746F6F62);
}

static int reset_nomutex(struct motor_workspace * ws) {
	uint16_t controlword;
	int res;
	pdebug("motor: %s: resetting motor (0x6040)\n", ws->name);
	res = get_16b_pdo_value_motor(ws, 0x6040, 0x00, &controlword);
	if (res < 0) {
		pdebug("motor: %s: error resetting motor (get %d)\n", ws->name, res);
		return -1;
	}
	controlword |= 0x0080;
	res = set_16b_pdo_value_motor(ws, 0x6040, 0x00, controlword);
	if (res < 0) {
		pdebug("motor: %s: error resetting motor (set %d)\n", ws->name, res);
		return -2;
	}
	return 0;
}

int reset_motor(struct motor_workspace * ws) {
	pthread_mutex_lock(&ws->busy);
	int res = reset_nomutex(ws);
	pthread_mutex_unlock(&ws->busy);
	return res;
}

static int home_nomutex(struct motor_workspace * ws, uint8_t method, uint32_t velocity1, uint32_t velocity2, uint32_t acceleration, int32_t offset, uint32_t timeout) {
	int res;
	uint16_t reaction_limit;
	
	pdebug("motor: %s: setting homing mode of operation 0x%02x (0x6060)\n", ws->name, 0x06);
	res = set_8b_pdo_value_motor(ws, 0x6060, 0x00, 0x06);
	if (res < 0) return -1;

	pdebug("motor: %s: setting homing method to %d (0x6098)\n", ws->name, method);
	res = set_8b_pdo_value_motor(ws, 0x6098, 0x00, method);
	if (res < 0) return -2;

	pdebug("motor: %s: setting homing offset to %d (0x607C)\n", ws->name, offset);
	res = set_32b_pdo_value_motor(ws, 0x607C, 0x00, offset);
	if (res < 0) return -3;
	
	pdebug("motor: %s: setting homing acceleration to %d (0x609A)\n", ws->name, acceleration);
	res = set_32b_pdo_value_motor(ws, 0x609A, 0x00, acceleration);
	if (res < 0) return -4;
	
	pdebug("motor: %s: setting homing speed to limit switch to %d (0x6099:01)\n", ws->name, velocity1);
	res = set_32b_pdo_value_motor(ws, 0x6099, 0x01, velocity1);
	if (res < 0) return -5;

	pdebug("motor: %s: setting homing speed to encoder reference to %d (0x6099:02)\n", ws->name, velocity2);
	res = set_32b_pdo_value_motor(ws, 0x6099, 0x02, velocity2);
	if (res < 0) return -6;

	res = get_16b_pdo_value_motor(ws, 0x3701, 0x00, &reaction_limit);
	if (res < 0) return -7;

	pdebug("motor: %s: setting no reaction to limit switch (0x3701)\n", ws->name);
	res = set_16b_pdo_value_motor(ws, 0x3701, 0x00, 0xFFFF);
	if (res < 0) return -8;

	res = reset_nomutex(ws);
	if (res < 0) return -9;

	res = start_nomutex(ws);
	if (res < 0) return -10;

	res = new_setpoint_motor(ws, true);
	if (res < 0) return -11;

	// wait for home completed
	res = wait_status_value(ws, 0x1400, 0x1400, timeout);
	if (res < 0) return -12;

	res = new_setpoint_motor(ws, false);
	if (res < 0) return -13;

	res = stop_nomutex(ws, true, 10000000);
	if (res < 0) return -14;

	pdebug("motor: %s: resetting previous reaction to limit switches (0x3701)\n", ws->name);
	res = set_16b_pdo_value_motor(ws, 0x3701, 0x00, reaction_limit);
	if (res < 0) return -15;

	return 0;
}

int home_motor(struct motor_workspace * ws, uint8_t method, uint32_t velocity1, uint32_t velocity2, uint32_t acceleration, int32_t offset, uint32_t timeout) {
	pthread_mutex_lock(&ws->busy);
	int res = home_nomutex(ws, method, velocity1, velocity2, acceleration, offset, timeout);
	pthread_mutex_unlock(&ws->busy);
	return res;
}

int check_homed_motor(struct motor_workspace * ws) {
	int res;
	uint16_t statusword;
	res = get_16b_pdo_value_motor(ws, 0x6041, 0x00, &statusword);
	if (res < 0) return -1;
	print_status(statusword);
	if ((statusword & 0x1000) == 0x1000) return 0;
	else return -1;
}

int set_accel_motor(struct motor_workspace * ws, uint32_t accel, uint32_t jerk) {
	int res;
	pthread_mutex_lock(&ws->busy);
	pdebug("motor: %s: setting acceleration to %d (0x6083)\n", ws->name, accel);
	res = set_32b_pdo_value_motor(ws, 0x6083, 0x00, accel);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -1;
	}
	pdebug("motor: %s: setting deceleration to %d (0x6084)\n", ws->name, accel);
	res = set_32b_pdo_value_motor(ws, 0x6084, 0x00, accel);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -2;
	}
	pdebug("motor: %s: setting jerk-limited acceleration %04x (0x6086)\n", ws->name, 0x0003);
	res = set_16b_pdo_value_motor(ws, 0x6086, 0x00, 0x0003);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -3;
	}
	res = set_32b_pdo_value_motor(ws, 0x60A4, 0x01, jerk);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -4;
	}
	res = set_32b_pdo_value_motor(ws, 0x60A4, 0x02, jerk);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -5;
	}
	res = set_32b_pdo_value_motor(ws, 0x60A4, 0x03, jerk);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -6;
	}
	res = set_32b_pdo_value_motor(ws, 0x60A4, 0x04, jerk);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -7;
	}
	pthread_mutex_unlock(&ws->busy);
	return 0;
}

int set_velocity_motor(struct motor_workspace * ws, int32_t velocity) {
	uint16_t controlword;
	int res;

	pthread_mutex_lock(&ws->busy);

	pdebug("motor: %s: setting profile velocity mode of operation %02x (0x6060)\n", ws->name, 0x03);
	res = set_8b_pdo_value_motor(ws, 0x6060, 0x00, 0x03);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -1;
	}

	uint16_t tol = abs(velocity) * 0.05;
	pdebug("motor: %s: setting velocity target tolerance to %d (0x606D)\n", ws->name, tol);
	res = set_16b_pdo_value_motor(ws, 0x606D, 0x00, tol);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -2;
	}

	pdebug("motor: %s: setting velocity target to %d (0x60FF)\n", ws->name, velocity);
	res = set_32b_pdo_value_motor(ws, 0x60FF, 0x00, velocity);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -2;
	}

	pdebug("motor: %s: unhalt movements (0x6040)\n", ws->name);
	res = get_16b_pdo_value_motor(ws, 0x6040, 0x00, &controlword);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -3;
	}

	controlword &= 0xFEFF;
	res = set_16b_pdo_value_motor(ws, 0x6040, 0x00, controlword);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -4;
	}

	res = start_nomutex(ws);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -5;
	}

	pthread_mutex_unlock(&ws->busy);
	return 0;
}

static int retrieve_velocity(struct motor_workspace * ws, int32_t * velocity) {
	return get_32b_pdo_value_motor(ws, 0x606C, 0x00, (uint32_t *) velocity);
}

int get_velocity_motor(struct motor_workspace * ws, int32_t * velocity) {
	if (ws->thread_running) {
		*velocity = ws->velocity;
		if (ws->thread_velocity_error) {
			pdebug("motor: %s: error getting velocity: thread error\n", ws->name);
			return -1;
		}
		else return 0;
	} else return retrieve_velocity(ws, velocity);
}

static int move_nomutex(struct motor_workspace * ws, bool absolute, int32_t position, int32_t velocity) {
	int res;
	uint16_t controlword;

	if (absolute && check_homed_motor(ws) < 0) {
		pdebug("motor: %s: refuse to move. not homed\n", ws->name);
		return -1;
	}

	pdebug("motor: %s: setting profile position mode of operation %02x (0x6060)\n", ws->name, 0x01);
	res = set_8b_pdo_value_motor(ws, 0x6060, 0x00, 0x01);
	if (res < 0) return -2;
	
	res = new_setpoint_motor(ws, false);
	if (res < 0) return -3;

	if (absolute) {
		pdebug("motor: %s: setting absolute movements (0x6040)\n", ws->name);
		res = get_16b_pdo_value_motor(ws, 0x6040, 0x00, &controlword);
		if (res < 0) return -4;
		controlword &= 0xFFBF;
		res= set_16b_pdo_value_motor(ws, 0x6040, 0x00, controlword);
		if (res < 0) return -5;
	} else {
		pdebug("motor: %s: setting relative movements (0x6040)\n", ws->name);
		res = get_16b_pdo_value_motor(ws, 0x6040, 0x00, &controlword);
		if (res < 0) return -6;
		controlword |= 0x0040;
		res = set_16b_pdo_value_motor(ws, 0x6040, 0x00, controlword);
		if (res < 0) return -7;
	}

	pdebug("motor: %s: setting velocity to %d (0x6081)\n", ws->name, velocity);
	res = set_32b_pdo_value_motor(ws, 0x6081, 0x00, velocity);
	if (res < 0) return -8;

	pdebug("motor: %s: setting immediate movement (0x6040)\n", ws->name);
	res = get_16b_pdo_value_motor(ws, 0x6040, 0x00, &controlword);
	if (res < 0) return -9;
	controlword |= 0x0020;
	res = set_16b_pdo_value_motor(ws, 0x6040, 0x00, controlword);
	if (res < 0) return -10;

	pdebug("motor: %s: unhalt movements (0x6040)\n", ws->name);
	res = get_16b_pdo_value_motor(ws, 0x6040, 0x00, &controlword);
	if (res < 0) return -11;
	controlword &= 0xFEFF;
	res = set_16b_pdo_value_motor(ws, 0x6040, 0x00, controlword);
	if (res < 0) return -12;

	pdebug("motor: %s: setting %s target to %d (0x607A)\n", ws->name, absolute?"position":"distance", position);
	res = set_32b_pdo_value_motor(ws, 0x607A, 0x00, position);
	if (res < 0) return -13;

	res = start_nomutex(ws);
	if (res < 0) return -14;

	pdebug("motor: %s: setting start travel (bit 4) on controlword (0x6040)\n", ws->name);
	res = new_setpoint_motor(ws, true);
	if (res < 0) return -15;

	return 0;
}

static int move(struct motor_workspace * ws, bool absolute, int32_t position, int32_t velocity) {
	pthread_mutex_lock(&ws->busy);
	int res = move_nomutex(ws, absolute, position, velocity);
	pthread_mutex_unlock(&ws->busy);
	return res;
}

int goto_motor(struct motor_workspace * ws, int32_t position, int32_t velocity) {
	pdebug("motor: %s: goto_motor pos=%d, vel=%d\n", ws->name, position, velocity);
	return move(ws, true, position, velocity);
}

int move_motor(struct motor_workspace * ws, int32_t displacement, int32_t velocity) {
	return move(ws, false, displacement, velocity);
}

static int retrieve_position(struct motor_workspace * ws, int32_t * position) {
	return get_32b_pdo_value_motor(ws, 0x6064, 0x00, (uint32_t *) position);
}

int get_position_motor(struct motor_workspace * ws, int32_t * position) {
	if (ws->thread_running) {
		*position = ws->position;
		if (ws->thread_position_error) return -1;
		else return 0;
	} else return retrieve_position(ws, position);
}

void * status_thread_motor(void * workspace) {
	struct motor_workspace * ws = (struct motor_workspace *) workspace;
	int res;
	ws->thread_running = true;
	while (1) {
		nanosleep((const struct timespec[]){{0, 200000000}}, NULL);
		if (ws->exit) {
			free(ws->name);
			free(ws);
			return NULL;
		}
		res = retrieve_position(ws, &ws->position);
		ws->thread_position_error = res < 0;
		res = retrieve_velocity(ws, &ws->velocity);
		ws->thread_velocity_error = res < 0;
	}
}

int launch_status_thread_motor(struct motor_workspace * ws) {
	int res;
	pthread_t thread;
	res = pthread_create(&thread, NULL, status_thread_motor, (void *) ws);
	if (res < 0) return -1;
	pthread_detach(thread);
	return 0;
}


int target_reached_motor(struct motor_workspace * ws, bool * reached) {
	uint16_t statusword, controlword;
	int res;
	// this function must be called protected by mutex ws->busy
	res = get_16b_pdo_value_motor(ws, 0x6041, 0x00, &statusword);
	if (res < 0) return -1;
	res = get_16b_pdo_value_motor(ws, 0x6040, 0x00, &controlword);
	if (res < 0) return -2;
	//print_status(statusword);
	//pdebug("motor: %s: controlword 0x%04x: 0x%04x " BYTES_TO_16_BINARY_PATTERN "\n", ws->name, 0x6040, controlword, BYTES_TO_16_BINARY(controlword));
	*reached = (statusword & 0x0400) && !(controlword & 0x100);
	if (*reached) pdebug("motor: %s: target reached\n", ws->name);
	return 0;
}

int wait_target_reached_motor(struct motor_workspace * ws, uint32_t timeout) {
	int res;
	const uint32_t granularity = 500000;
	bool reached = false;
	uint64_t i = 0;
	pthread_mutex_lock(&ws->busy);
	pdebug("motor: %s: waiting to reach target...\n", ws->name);
	while (i*granularity < timeout) {
		if (i != 0) nanosleep((const struct timespec[]){{0, granularity*1000}}, NULL);
		i++;
		res = target_reached_motor(ws, &reached);
		if (res < 0) {
			pthread_mutex_unlock(&ws->busy);
			return -2;
		}
		if (reached) {
			pthread_mutex_unlock(&ws->busy);
			return 0;
		}
	}
	pdebug("motor: %s: timeout while waiting for not busy\n", ws->name);
	pthread_mutex_unlock(&ws->busy);
	return -1;
}

static int start_nomutex(struct motor_workspace * ws) {
	int res;
	pdebug("motor: %s: starting motor\n", ws->name);
	//set_and_check(ws, 0x6041, 0x00E9, 0x21, 0x6040, 0xFF76, 0x0006, 10000000);
	//set_and_check(ws, 0x6041, 0x00EB, 0x23, 0x6040, 0xFF77, 0x0007, 10000000);
	//set_and_check(ws, 0x6041, 0x00EF, 0x27, 0x6040, 0xFF7F, 0x000F, 10000000);
	res = set_and_check(ws, 0x6041, 0x0069, 0x21, 0x6040, 0xFF76, 0x0006, 10000000);
	if (res < 0) return -1;
	res = set_and_check(ws, 0x6041, 0x006B, 0x23, 0x6040, 0xFF77, 0x0007, 10000000);
	if (res < 0) return -2;
	res = set_and_check(ws, 0x6041, 0x006F, 0x27, 0x6040, 0xFF7F, 0x000F, 10000000);
	if (res < 0) return -3;
	return 0;
}

int start_motor(struct motor_workspace * ws) {
	int res;
	pthread_mutex_lock(&ws->busy);
	res = start_nomutex(ws);
	pthread_mutex_unlock(&ws->busy);
	return res;
}

static int stop_nomutex(struct motor_workspace * ws, bool await_stop, uint32_t timeout) {
	int res;
	uint16_t setword;
	pdebug("motor: %s: stopping...\n", ws->name);
	if (await_stop) {
		res = set_and_check(ws, 0x6041, 0x00EF, 0x21, 0x6040, 0xFF76, 0x0006, timeout);
		if (res < 0) return -1;
	} else {
		res = get_16b_pdo_value_motor(ws, 0x6040, 0x00, &setword);
		if (res < 0) return -2;
		setword = (setword & 0xFF76) | 0x0006;
		res = set_16b_pdo_value_motor(ws, 0x6040, 0x00, setword);
		if (res < 0) return -3;
	}
	return 0;
}

int stop_motor(struct motor_workspace * ws, bool await_stop, uint32_t timeout) {
	int res;
	pthread_mutex_lock(&ws->busy);
	res = stop_nomutex(ws, await_stop, timeout);
	pthread_mutex_unlock(&ws->busy);
	return res;
}

int new_setpoint_motor(struct motor_workspace * ws, bool newsetpoint) {
	int res;
	uint16_t controlword;
	// this function must be called protected by mutex ws->busy
	res = get_16b_pdo_value_motor(ws, 0x6040, 0x00, &controlword);
	if (res < 0) return -1;
	if (newsetpoint) {
		controlword |= 0x0010;
	} else {
		controlword &= 0xFFEF;
	}
	res = set_16b_pdo_value_motor(ws, 0x6040, 0x00, controlword);
	if (res < 0) return -2;
	return 0;
}

int auto_setup_motor(struct motor_workspace * ws) {
	int res;
	int i;
	uint16_t value16 = 0;

	pthread_mutex_lock(&ws->busy);

	pdebug("motor: %s: setting enable voltage (bit 1) and disabling quick stop (bit 2) on controlword to %04x (0x6040)\n", ws->name, 0x0006);
	res = set_16b_pdo_value_motor(ws, 0x6040, 0x00, 0x0006);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -1;
	}

	pdebug("motor: %s: setting auto setup mode of operation %02x (0x6060)\n", ws->name, 0x00FE);
	res = set_8b_pdo_value_motor(ws, 0x6060, 0x00, 0xFE);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -2;
	}

	pdebug("motor: %s: setting enable switched on (bit 0), enable voltage (bit 1) and disable quick stop (bit 2) on controlword to %04x (0x6040)\n", ws->name, 0x0007);
	res = set_16b_pdo_value_motor(ws, 0x6040, 0x00, 0x0007);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -3;
	}

	pdebug("motor: %s: setting enable switched on (bit 0), enable voltage (bit 1) and disable quick stop (bit 2) and enable operation (bit 3) on controlword to %04x (0x6040)\n", ws->name, 0x000F);
	res = set_16b_pdo_value_motor(ws, 0x6040, 0x00, 0x000F);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -4;
	}

	pdebug("motor: %s: setting enable switched on (bit 0), enable voltage (bit 1) and disable quick stop (bit 2), enable operation (bit 3) and start travel of autosetup on controlword to %04x (0x6040)\n", ws->name, 0x001F);
	res = set_16b_pdo_value_motor(ws, 0x6040, 0x00, 0x001F);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -5;
	}

	i = 0;
	while (i<20) {
		res = get_16b_pdo_value_motor(ws, 0x6041, 0x00, &value16);
		if (res < 0) {
			pthread_mutex_unlock(&ws->busy);
			return -6;
		}
		pdebug("motor: %s: data: %04x (" BYTES_TO_16_BINARY_PATTERN ")\n\n", ws->name, value16, BYTES_TO_16_BINARY(value16));
		if (value16&0x1000) break; // bit 12 means auto setup finished
		nanosleep((const struct timespec[]){{1, 0}}, NULL);
		i++;
	}
	if (!(value16&0x1000)) {
		pdebug("motor: %s: timeout performing auto setup\n", ws->name);
	} else if (value16&0x0400) { // bit 10 means encoder found
		pdebug("motor: %s: encoder found\n", ws->name);
	} else {
		pdebug("motor: %s: encoder not found\n", ws->name);
	}

	pdebug("motor: %s: shutting down (0x6040)\n", ws->name);
	res = set_16b_pdo_value_motor(ws, 0x6040, 0x00, 0x0000);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -7;
	}

	pthread_mutex_unlock(&ws->busy);
	return 0;
}

void print_status(uint16_t statusword) {
	pdebug("motor: status word 0x6041: 0x%04x " BYTES_TO_16_BINARY_PATTERN, statusword, BYTES_TO_16_BINARY(statusword));
	pdebug_bare(", RTSO (0) %d", (statusword>>0)&0x1);
	pdebug_bare(", SO (1) %d", (statusword>>1)&0x1);
	pdebug_bare(", OE (2) %d", (statusword>>2)&0x1);
	pdebug_bare(", FAULT (3) %d", (statusword>>3)&0x1);
	pdebug_bare(", VE (4) %d", (statusword>>4)&0x1);
	pdebug_bare(", QS (5) %d", (statusword>>5)&0x1);
	pdebug_bare(", SOD (6) %d", (statusword>>6)&0x1);
	pdebug_bare(", WARN (7) %d", (statusword>>7)&0x1);
	pdebug_bare(", SYNC (8) %d", (statusword>>8)&0x1);
	pdebug_bare(", TARG (10) %d", (statusword>>10)&0x1);
	pdebug_bare(", ILA (11) %d", (statusword>>11)&0x1);
	pdebug_bare("\n");
}

void print_status_motor(struct motor_workspace * ws) {
	uint16_t statusword;
	get_16b_pdo_value_motor(ws, 0x6041, 0x00, &statusword);
	print_status(statusword);
}

int wait_status_value(struct motor_workspace * ws, uint16_t status_mask, uint16_t status_value, uint32_t timeout) {
	// this function must be called protected by mutex ws->busy
	int res;
	uint16_t statusword;
	const int granularity = 500000;
	uint32_t i;
	res = get_16b_pdo_value_motor(ws, 0x6041, 0x00, &statusword);
	if (res < 0) return -1;
	i = 0;
	while (((statusword & status_mask) != status_value) && i*granularity<timeout) {
		//print_status(statusword);
		res = get_16b_pdo_value_motor(ws, 0x6041, 0x00, &statusword);
		if (res < 0) return -2;
		nanosleep((const struct timespec[]){{0, granularity*1000}}, NULL);
		i++;
	}
	if (i*granularity>=timeout) {
		pdebug("motor: %s: timeout\n", ws->name);
		return -3;
	}
	return 0;
	
}

static int set_and_check(struct motor_workspace * ws, uint16_t checkaddr, uint16_t checkmask, uint16_t checkvalue, uint16_t setaddr, uint16_t setmask, uint16_t setvalue, uint32_t timeout) {
	// this function must be called protected by mutex ws->busy
	int res;
	const int granularity = 500000;
	uint32_t i;
	uint16_t checkword, setword;
	//pdebug("motor: %s: set_and_check checkaddr=0x%04x, checkmask=0x%04x, checkvalue=0x%04x, setaddr=0x%04x, setmask=0x%04x, setvalue=0x%04x\n", ws->name, checkaddr, checkmask, checkvalue, setaddr, setmask, setvalue);
	res = get_16b_pdo_value_motor(ws, checkaddr, 0x00, &checkword);
	if (res < 0) return -1;
	i = 0;
	while (((checkword & checkmask) != checkvalue) && i*granularity<timeout) {
		if (i == 0) {
			res = get_16b_pdo_value_motor(ws, setaddr, 0x00, &setword);
			if (res < 0) return -2;
			setword = (setword & setmask) | setvalue;
			res = set_16b_pdo_value_motor(ws, setaddr, 0x00, setword);
			if (res < 0) return -3;
		}
		res = get_16b_pdo_value_motor(ws, checkaddr, 0x00, &checkword);
		if (res < 0) return -4;
		//if (checkaddr == 0x6041) print_status(checkword);
		//else pdebug("motor: %s: checkword 0x%04x: 0x%04x " BYTES_TO_16_BINARY_PATTERN "\n", ws->name, checkaddr, checkword, BYTES_TO_16_BINARY(checkword));
		nanosleep((const struct timespec[]){{0, granularity*1000}}, NULL);
		i++;
	}
	if (i*granularity>=timeout) {
		pdebug("motor: %s: timeout\n", ws->name);
		return -5;
	}
	return 0;
}

int get_errors_motor(struct motor_workspace * ws) {
	uint8_t errors;
	int res;
	res = get_8b_pdo_value_motor(ws, 0x1001, 0x00, &errors);
	if (res < 0) return -1;
	pdebug("motor: %s: errors 0x%02x " BYTE_TO_BINARY_PATTERN "\n", ws->name, errors, BYTE_TO_BINARY(errors));
	return 0;
}

int get_pdo_value_motor(struct motor_workspace * ws, uint16_t index, uint16_t subindex, uint32_t * value32, int bytes) {
	uint16_t t_id;
	int res;
	if (ws == NULL) return -1;
	pthread_mutex_lock(&ws->pdo_busy);
	res = request_canopen_modbus(ws->modbus_ws, false, index, subindex, bytes, NULL, &t_id);
	if (res < 0) {
		pdebug("motor: %s: error request_modbus for check (%d)\n", ws->name, res);
		pthread_mutex_unlock(&ws->pdo_busy);
		return -2;
	}
	res = get_canopen_modbus(ws->modbus_ws, value32, t_id, 100000);
	if (res < 0) {
		pdebug("motor: %s: error get_canopen_modbus for check (%d)\n", ws->name, res);
		pthread_mutex_unlock(&ws->pdo_busy);
		return -3;
	}
	pthread_mutex_unlock(&ws->pdo_busy);
	return 0;
}

int get_32b_pdo_value_motor(struct motor_workspace * ws, uint16_t index, uint16_t subindex, uint32_t * value32) {
	return get_pdo_value_motor(ws, index, subindex, value32, 4);
}

int get_16b_pdo_value_motor(struct motor_workspace * ws, uint16_t index, uint16_t subindex, uint16_t * value16) {
	return get_pdo_value_motor(ws, index, subindex, (uint32_t *) value16, 2);
}

int get_8b_pdo_value_motor(struct motor_workspace * ws, uint16_t index, uint16_t subindex, uint8_t * value8) {
	return get_pdo_value_motor(ws, index, subindex, (uint32_t *) value8, 1);
}

int set_pdo_value_motor(struct motor_workspace * ws, uint16_t index, uint16_t subindex, uint32_t value32, int bytes) {
	uint16_t t_id;
	uint32_t data32;
	uint32_t max_mask;
	char error_fmt[] = "error checking. got 0x%00x\n"; //Do not change without changing also below
	int res;
	if (ws == NULL) return -1;
	if (bytes > 4) return -2;
	pthread_mutex_lock(&ws->pdo_busy);
	//pdebug("motor: %s: ---> set_%db_pdo_value_motor 0x%04x:%02x = 0x%08x " BYTES_TO_32_BINARY_PATTERN "\n", ws->name, bytes*8, index, subindex, value32, BYTES_TO_32_BINARY(value32));
	res = request_canopen_modbus(ws->modbus_ws, true, index, subindex, bytes, (uint8_t*) &value32, &t_id);
	if (res < 0) {
		pdebug("motor: %s: error request_modbus\n", ws->name);
		pthread_mutex_unlock(&ws->pdo_busy);
		return -3;
	}
	res = get_canopen_modbus(ws->modbus_ws, &data32, t_id, 100000);
	if (res < 0) {
		pdebug("motor: %s: error get_canopen_modbus (%d) index=0x%04x subindex=0x%04x value32=0x%08x\n", ws->name, res, index, subindex, value32);
		pthread_mutex_unlock(&ws->pdo_busy);
		return -4;
	}
	//TODO: call get_pdo_value to check. it's the same code as here
	res = request_canopen_modbus(ws->modbus_ws, false, index, subindex, bytes, NULL, &t_id);
	if (res < 0) {
		pdebug("motor: %s: error request_modbus for check\n", ws->name);
		pthread_mutex_unlock(&ws->pdo_busy);
		return -5;
	}
	res = get_canopen_modbus(ws->modbus_ws, &data32, t_id, 100000);
	if (res < 0) {
		pdebug("motor: %s: error get_canopen_modbus for check\n", ws->name);
		pthread_mutex_unlock(&ws->pdo_busy);
		return -6;
	}
	max_mask = (((uint64_t) 1)<<(bytes*8)) - 1;
	//pdebug("motor: %s: ---> set_pdo_value_motor data32=0x%08x, value32=0x%08x, max_mask=0x%08x\n", ws->name, data32, value32, max_mask);
	if ((data32&max_mask) != (value32&max_mask)) {
		error_fmt[24] = (bytes*2)+'0';
		pdebug(error_fmt, (data32&(((uint64_t)1)<<(bytes*8)))-1);
		pthread_mutex_unlock(&ws->pdo_busy);
		return -7;
	}
	pthread_mutex_unlock(&ws->pdo_busy);
	return 0;
}

int set_32b_pdo_value_motor(struct motor_workspace * ws, uint16_t index, uint16_t subindex, uint32_t value32) {
	return set_pdo_value_motor(ws, index, subindex, value32, 4);
}

int set_16b_pdo_value_motor(struct motor_workspace * ws, uint16_t index, uint16_t subindex, uint16_t value16) {
	return set_pdo_value_motor(ws, index, subindex, (uint32_t) value16, 2);
}

int set_8b_pdo_value_motor(struct motor_workspace * ws, uint16_t index, uint16_t subindex, uint8_t value8) {
	return set_pdo_value_motor(ws, index, subindex, (uint32_t) value8, 1);
}
