#define FIRMWARE_VERSION_STRING "shutter-commander-1"

struct event {
	uint32_t delay;
	uint8_t shutters;
};

const int dout_pins[8] = {  9, 10, 5, 4, 13,  6, 11, 12 };
//const int din_pin[8]  = { A4, A5, 1, 0, A0, A1, A2, A3 };
char * command;
uint16_t command_alloc;
int command_i;
struct event * table;
uint16_t nb_events;
uint16_t table_i;
uint16_t events_to_read;

bool shuttering;
uint16_t running_event;
uint32_t cumulated_delay;

void pdebug(const char * fmt, ...) {
	char buf[100];
	va_list args;
        va_start(args, fmt);
        vsprintf(buf, fmt, args);
        va_end(args);
	Serial.print(buf);
}

void write_32b(uint8_t * dst, uint32_t word_32b) {
	dst[0] = (word_32b >> 24) & 0xff;
	dst[1] = (word_32b >> 16) & 0xff;
	dst[2] = (word_32b >>  8) & 0xff;
	dst[3] = (word_32b >>  0) & 0xff;
}

void write_16b(uint8_t * dst, uint16_t word_16b) {
	dst[0] = (word_16b >>  8) & 0xff;
	dst[1] = (word_16b >>  0) & 0xff;
}

uint16_t read_16b(uint8_t * dst) {
	return (uint16_t) 0 | ((uint16_t) dst[0] << 8) | ((uint16_t) dst[1] << 0);
}

uint32_t read_32b(uint8_t * dst) {
	return (uint32_t) 0 | ((uint32_t) dst[0] << 24) | ((uint32_t) dst[1] << 16) | ((uint32_t) dst[2] << 8) | ((uint32_t) dst[3] << 0);
}

ISR(TIMER1_COMPA_vect) {
	bool state;
	// timer1 interrupt
	if (shuttering) {
		cumulated_delay++;
		//Serial.print("table[");Serial.print(running_event);
		//Serial.print("].delay=");Serial.println(table[running_event].delay);
		//Serial.print("cumulated_delay=");Serial.println(cumulated_delay);
		if (cumulated_delay >= table[running_event].delay) {
			// do shutter
			int i;
			for (i=0; i<8; i++) {
				state = ((table[running_event].shutters >> i) & 1) ? HIGH : LOW;
				digitalWrite(dout_pins[i], state);
				// do not print anything to not interfere with get_shutters command
				//Serial.print(state);
			}
			//Serial.print("\n");
			running_event++;
			if (running_event == nb_events) shuttering = false;
			cumulated_delay = 0;
		}
	}
}

void setup() {
	int i;

	cli(); //stop interrupts
	TCCR1A = 0; // set entire TCCR1A register to 0
	TCCR1B = 0; // set entire TCCR1B register to 0
	TCNT1 = 0; // initialize counter value to 0
	OCR1A = 1562; // 100.032 ms period (~ 10 Hz)
	// turn on CTC mode
	TCCR1B |= (1 << WGM12);
	// Set CS12 and CS10 bits for 1024 prescaler
	TCCR1B |= (1 << CS12) | (1 << CS10);
	// enable timer compare interrupt
	TIMSK1 |= (1 << OCIE1A);
	sei(); //allow interrupts

	for (i=0; i<8; i++) {
		digitalWrite(dout_pins[i], LOW);
		pinMode(dout_pins[i], OUTPUT);
	}
	Serial.begin(921600);

	command_alloc = 50;
	command = (char *) malloc(command_alloc);
	command_i = 0;
	table = NULL;
	table_i = 0;
	nb_events = 0;
	events_to_read = 0;

	running_event = 0;
	cumulated_delay = 0;
	shuttering = false;
}

void new_table(uint16_t number_of_events) {
	if (shuttering) {
		//pdebug("error: unable to create new table while shuttering\n");
		return;
	}
	nb_events = number_of_events;
	//pdebug("creating table with %d events...\n", nb_events);
	if (table != NULL) {
		//pdebug("freeing previous table...\n");
		free(table);
		table = NULL;
	}
	table_i = 0;
	events_to_read = 0;
	//pdebug("allocating %d bytes...\n", nb_events*sizeof(struct event));
	table = (struct event *) malloc(nb_events*sizeof(struct event));
	if (table == NULL) {
		//pdebug("error: out of memory for table\n");
		return;
	}
	memset(table, 0, nb_events*sizeof(struct event));
	events_to_read = nb_events;
}

void add_event(uint8_t * command) {
	if (shuttering) {
		//pdebug("error: unable to create new table while shuttering\n");
		return;
	}
	table[table_i].delay = read_32b(command);
	table[table_i].shutters = command[4];
	//pdebug("event delay %lu, shutters 0x%02x\n", table[table_i].delay, table[table_i].shutters);
	table_i++;
	events_to_read--;
}

void reset_command() {
	command_i = 0;
	command[0] = 0;
}

void print_table() {
	uint16_t i;
	pdebug("nb_events %d; ", nb_events);
	for (i=0; i<nb_events; i++) {
		pdebug("event %d, delay %lu, shutters 0x%02x; ", i, table[i].delay, table[i].shutters);
	}
	pdebug("\n");
}

void print_shutters() {
	int i;
	Serial.print(shuttering ? 1 : 0);
	for (i=0; i<8; i++) {
		Serial.print(digitalRead(dout_pins[i]) == HIGH ? 1 : 0);
	}
	Serial.print("\n");
}

void act(char * cmd) {
	int i = cmd[4] - '0'; // if it's not '0' or '1', it will be evaluated as LOW, anyway
	digitalWrite(dout_pins[i], cmd[6]=='1'? HIGH : LOW);
	Serial.print("acted\n");
}

void treat_cmd(char * cmd) {
	if (cmd[0] == 0) return;
	if (!strncmp(cmd, "get_shutters", 13)) {
		print_shutters();
	} else if (!strncmp(cmd, "act:", 4)) { // 4 because there is more after ':'
		act(cmd);
	} else if (!strncmp(cmd, "start", 6)) {
		if (nb_events == 0) {
			pdebug("error: no table available\n");
			return;
		}
		Serial.print("started\n");
		running_event = 0;
		cumulated_delay = 0;
		shuttering = true;
	} else if (!strncmp(cmd, "stop", 5)) {
		shuttering = false;
		Serial.print("stopped\n");
	} else if (!strncmp(cmd, "print", 6)) {
		print_table();
	} else if (!strncmp(cmd, "$01F", 5)) {
		pdebug("%s\n", FIRMWARE_VERSION_STRING);
	} else {
		pdebug("?\n");
	}
}

void loop() {
	char c;
	if (Serial.available() == 0) {
		return;
	}
	c = Serial.read();
	//if (c > ' ') pdebug("i:%d, char:%c\n", command_i, c);
	//else pdebug("i:%d, char:0x%02x\n", command_i, (uint8_t) c);
	if (c == '\n' && events_to_read == 0) {
		command[command_i] = 0;
		treat_cmd(command);
		reset_command();
	} else {
		if (command_i > command_alloc - 2) {
			command_alloc += 50;
			command = realloc(command, command_alloc);
			if (command == NULL) {
				pdebug("error: out of memory for command\n");
				reset_command();
				events_to_read = 0;
				return;
			}

		}
		command[command_i] = c;
		command_i++;
		// table command is special because we create events as we receive them.
		// This increases the amount of memory available for the table, as we
		// do not need to keep a copy of the entire command, which is essentially
		// the same size as the table itself
		if (command_i == 6+2 && !strncmp(command, "table:", 6)) {
			new_table(read_16b((uint8_t *) command+6));
			reset_command();
		} else if (events_to_read > 0 && command_i == 5) {
			add_event((uint8_t *) command);
			reset_command();
		}
	}
}

