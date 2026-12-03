/*
 * Copyright (c) 2019-2022 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef motor_h
#define motor_h

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "../common/modbus.h"

#ifndef BYTES_TO_32_BINARY_PATTERN
	#define BYTES_TO_32_BINARY_PATTERN BYTES_TO_16_BINARY_PATTERN " " BYTES_TO_16_BINARY_PATTERN
	#define BYTES_TO_32_BINARY(bytes32b) \
	BYTES_TO_16_BINARY(((bytes32b)>>16)&0xffff), \
	BYTES_TO_16_BINARY(((bytes32b)>>0)&0xffff)
#endif /* BYTES_TO_32_BINARY_PATTERN */

#ifndef BYTES_TO_16_BINARY_PATTERN
	#define BYTES_TO_16_BINARY_PATTERN BYTE_TO_BINARY_PATTERN " " BYTE_TO_BINARY_PATTERN
	#define BYTES_TO_16_BINARY(bytes16b) \
	BYTE_TO_BINARY(((bytes16b)>>8)&0xff), \
	BYTE_TO_BINARY(((bytes16b)>>0)&0xff)
#endif // BYTES_TO_16_BINARY_PATTERN

#ifndef BYTE_TO_BINARY_PATTERN
	#define BYTE_TO_BINARY_PATTERN "%c%c%c%c %c%c%c%c"
	#define BYTE_TO_BINARY(byte) \
	((byte) & 0x80 ? '1' : '0'), \
	((byte) & 0x40 ? '1' : '0'), \
	((byte) & 0x20 ? '1' : '0'), \
	((byte) & 0x10 ? '1' : '0'), \
	((byte) & 0x08 ? '1' : '0'), \
	((byte) & 0x04 ? '1' : '0'), \
	((byte) & 0x02 ? '1' : '0'), \
	((byte) & 0x01 ? '1' : '0')
	
#endif /* BYTE_TO_BINARY_PATTERN */

enum pos_units_motor {um, mdeg};
enum vel_units_motor {um_s, mHz};

struct motor_workspace {
	struct modbus_workspace * modbus_ws;
	char * name;
	pthread_mutex_t busy, pdo_busy;
	int32_t position, velocity;
	bool thread_running, thread_position_error, thread_velocity_error, exit;
};

struct motor_workspace * init_motor(const char *, const char *);
int free_motor(struct motor_workspace *);
int config_motor(struct motor_workspace *, enum pos_units_motor, enum vel_units_motor, uint32_t, uint32_t, uint32_t, bool, bool, uint32_t, uint32_t, uint32_t, uint32_t);
int auto_setup_motor(struct motor_workspace *);
int factory_settings_motor(struct motor_workspace *);
int reboot_motor(struct motor_workspace *);
int reset_motor(struct motor_workspace *);

int config_home_switch_motor(struct motor_workspace *, bool, bool);
int config_pos_limit_motor(struct motor_workspace *, bool, bool);
int config_neg_limit_motor(struct motor_workspace *, bool, bool);
int get_home_switch_status_motor(struct motor_workspace *);
int get_pos_limit_status_motor(struct motor_workspace *);
int get_neg_limit_status_motor(struct motor_workspace *);
int set_gear_ratio_motor(struct motor_workspace *, uint32_t, uint32_t);
int set_feedback_selection_motor(struct motor_workspace *, uint8_t, bool, bool, bool);
int set_encoder_resolution_motor(struct motor_workspace *, uint32_t, uint32_t);
int set_feed_constant_motor(struct motor_workspace *, uint32_t, uint32_t);

int home_motor(struct motor_workspace *, uint8_t, uint32_t, uint32_t, uint32_t, int32_t, uint32_t);

int set_accel_motor(struct motor_workspace *, uint32_t, uint32_t);
int set_velocity_motor(struct motor_workspace *, int32_t);
int get_velocity_motor(struct motor_workspace *, int32_t *);
int goto_motor(struct motor_workspace *, int32_t, int32_t);
int move_motor(struct motor_workspace *, int32_t, int32_t);
int get_position_motor(struct motor_workspace *, int32_t *);
int launch_status_thread_motor(struct motor_workspace *);

int start_motor(struct motor_workspace *);
int stop_motor(struct motor_workspace *, bool, uint32_t);

int target_reached_motor(struct motor_workspace *, bool *);
int wait_target_reached_motor(struct motor_workspace *, uint32_t);

void print_status_motor(struct motor_workspace *);
int get_errors_motor(struct motor_workspace *);

#endif /* motor_h */
