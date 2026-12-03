/*
 * Copyright (c) 2021-2025 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#define _POSIX_C_SOURCE 200809L
#include <string.h>
#include <sys/socket.h>

#include "comms.h"

static void * watchdog_thread(void *);

struct comms_workspace * init_comms(const char * name, enum comms_protocol proto) {
	int res;
	struct comms_workspace * ws = (struct comms_workspace *) malloc(sizeof(struct comms_workspace));
	memset(ws, 0, sizeof(struct comms_workspace));
	ws->mutex = (pthread_mutex_t *) malloc(sizeof(pthread_mutex_t));
	res = pthread_mutex_init(ws->mutex, NULL);
	if (res != 0) {
		perror("comms: pthread_mutex_init");
		free(ws->mutex);
		free(ws);
		return NULL;
	}
	ws->name = strdup(name);
	ws->exit = false;
	ws->protocol = proto;
	ws->socket = -1;
	ws->error = false;
	return ws;
}

void free_comms(struct comms_workspace * ws) {
	pthread_mutex_lock(ws->mutex);
	if (ws->socket!=-1) close(ws->socket);
	ws->exit = true;
	pthread_mutex_unlock(ws->mutex);
	// actual free done in watchdog thread before exiting
}

int new_comms(struct comms_workspace * ws, const char * ip_address, int port) {
	int res;
	pthread_t thread;
	memset(&ws->server_addr, 0, sizeof(struct sockaddr_in));
	ws->server_addr.sin_family = AF_INET;
	ws->server_addr.sin_port = htons(port);
	res = inet_pton(AF_INET, ip_address, &ws->server_addr.sin_addr);
	if (res == 0) {
		pdebug("comms %s %s: inet_pton: invalid address: %s\n", ws->protocol==TCP?"tcp":"udp", ws->name, ip_address);
		return -2;
	}
	if (res == -1) {
		perror("comms: inet_pton");
		pdebug("comms %s %s: inet_pton %s:%d", ws->protocol==TCP?"tcp":"udp", ws->name, ip_address, port);
		return -1;
	}
	ws->remote_ip = strdup(ip_address);
	ws->port = port;
	res = pthread_create(&thread, NULL, watchdog_thread, (void *) ws);
	if (res != 0) {
		perror("comms: pthread_create watchdog");
		return -2;
	}
	return 0;

}

int connect_tcp(struct comms_workspace * ws) {
	int res;
	ws->socket = socket(AF_INET, SOCK_STREAM, 0);
	if (ws->socket == -1) {
		perror("comms tcp: socket");
		ws->error = true;
		return -1;
	}
	/*
	struct sockaddr_in localaddr;
	localaddr.sin_family = AF_INET;
	localaddr.sin_addr.s_addr = inet_addr("192.168.100.2");
	localaddr.sin_port = 0;
	res = bind(ws->socket, (struct sockaddr *) &localaddr, sizeof(localaddr));
	if (res == -1) {
		pdebug("comms tcp %s: bind error to %s:%d\n", ws->name, ws->remote_ip, ws->port);
		perror("comms tcp: bind");
		ws->error = true;
		return -3;
	}
	*/
	res = connect(ws->socket, (const struct sockaddr *) &ws->server_addr, sizeof(struct sockaddr));
	if (res == -1) {
		pdebug("comms tcp %s: connect error to %s:%d\n", ws->name, ws->remote_ip, ws->port);
		perror("comms tcp: connect");
		ws->error = true;
		return -2;
	}
	ws->error = false;
	return 0;
}

int connect_udp(struct comms_workspace * ws) {
	int res;
	int option_value;
	ws->socket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
	if (ws->socket == -1) {
		perror("comms udp: socket");
		ws->error = true;
		return -1;
	}
	if (ws->server_addr.sin_addr.s_addr == htonl(INADDR_BROADCAST)) {
		option_value = 1;
		res = setsockopt(ws->socket, SOL_SOCKET, SO_BROADCAST, &option_value, sizeof(option_value));
		if (res != 0) {
			perror("comms udp: setsockopt");
			ws->error = true;
			return -2;
		}
	}
	ws->error = false;
	return 0;
}

static int connect_comms_nomutex(struct comms_workspace * ws) {
	int res = -10;
	if (ws == NULL) return -100;
	if (ws->socket != -1) {
		pdebug("comms %s: connect_comms %s: closing socket %d\n", ws->protocol==TCP?"tcp":"udp", ws->name, ws->socket);
		close(ws->socket);
	}
	if (ws->protocol == TCP) res = connect_tcp(ws);
	if (ws->protocol == UDP) res = connect_udp(ws);
	return res;
}

int connect_comms(struct comms_workspace * ws) {
	pthread_mutex_lock(ws->mutex);
	int res = connect_comms_nomutex(ws);
	pthread_mutex_unlock(ws->mutex);
	return res;
}

void set_error_comms(struct comms_workspace * ws) {
	ws->error = true;
}

int wait_for_write_ready(int socket, int timeout_us) {
	fd_set fdset;
	struct timeval timeout_tv;
	timeout_tv.tv_sec = timeout_us/1000000;
	timeout_tv.tv_usec = timeout_us%1000000;
	FD_ZERO(&fdset);
	FD_SET(socket, &fdset);
	if (timeout_us < 0) return select(socket+1, NULL, &fdset, NULL, NULL);
	else return select(socket+1, NULL, &fdset, NULL, &timeout_tv);
}

int wait_for_read_ready(int socket, int timeout_us) {
	fd_set fdset;
	struct timeval timeout_tv;
	timeout_tv.tv_sec = timeout_us/1000000;
	timeout_tv.tv_usec = timeout_us%1000000;
	FD_ZERO(&fdset);
	FD_SET(socket, &fdset);
	if (timeout_us < 0) return select(socket+1, &fdset, NULL, NULL, NULL);
	else return select(socket+1, &fdset, NULL, NULL, &timeout_tv);
}

int wait_for_read_readies(int * sockets, int nb_sockets, fd_set * fdset, pthread_mutex_t * mutex, int timeout_us) {
	int highest;
	struct timeval timeout_tv;
	int i;
	timeout_tv.tv_sec = timeout_us/1000000;
	timeout_tv.tv_usec = timeout_us%1000000;
	FD_ZERO(fdset);
	highest = -1;
	if (mutex != NULL) pthread_mutex_lock(mutex);
	for (i=0; i<nb_sockets; i++) {
		if (sockets[i] != -1) {
			FD_SET(sockets[i], fdset);
			// retain max
			highest = highest > sockets[i] ? highest : sockets[i];
		}
	}
	if (mutex != NULL) pthread_mutex_unlock(mutex);
	if (timeout_us < 0) return select(highest+1, fdset, NULL, NULL, NULL);
	else return select(highest+1, fdset, NULL, NULL, &timeout_tv);
}

static void * watchdog_thread(void * workspace) {
	struct comms_workspace * ws = (struct comms_workspace *) workspace;
	pdebug("comms %s %s: launched watchdog on %s:%d\n", ws->protocol==TCP?"tcp":"udp", ws->name, ws->remote_ip, ws->port);
	while (true) {
		pthread_mutex_lock(ws->mutex);
		if (ws->exit) { // free and exit
			pdebug("comms %s %s: exiting watchdog thread for %s:%d...\n", ws->protocol==TCP?"tcp":"udp", ws->name, ws->remote_ip, ws->port);
			free(ws->mutex);
			free(ws);
			return NULL;
		}
		if (ws->error) {
			pdebug("comms %s %s: connection error on %s:%d, trying to recover...\n", ws->protocol==TCP?"tcp":"udp", ws->name, ws->remote_ip, ws->port);
			connect_comms_nomutex(ws);
		}
		pthread_mutex_unlock(ws->mutex);
		sleep(10);
	}
}

int check_error(struct comms_workspace * ws) {
	if (ws == NULL) {
		pdebug("comms check_error: workspace null\n");
		return -1;
	}
	if (ws->exit) {
		pdebug("comms check_error %s %s: error. waiting to be exited by watchdog\n", ws->protocol==TCP?"tcp":"udp", ws->name);
		return -2;
	}
	if (ws->error) {
		pdebug("comms check_error %s %s: error is set\n", ws->protocol==TCP?"tcp":"udp", ws->name);
		return -3;
	}
	return 0;
}

static int send_comms_nomutex(struct comms_workspace * ws, const char * data, int len) {
	int i;
	int res = check_error(ws);
	if (res < 0) return res;
	i = 0;
	while (1) {
		i++;
		res = -10;
		if (ws->protocol == TCP) res = send(ws->socket, data, len, 0);
		if (ws->protocol == UDP) res = sendto(ws->socket, data, len, 0, (struct sockaddr *) &ws->server_addr, sizeof(struct sockaddr));
		if (res < 0 || res != len) {
			pdebug("comms %s %s: send_comms error sending to %s:%d\n", ws->protocol==TCP?"tcp":"udp", ws->name, ws->remote_ip, ws->port);
			if (ws->protocol == TCP) perror("comms tcp: send");
			if (ws->protocol == UDP) perror("comms udp: sendto");
			if (i == 2) {
				ws->error = true;
				return res;
			} else {
				pdebug("comms %s %s: send_comms trying to recover...\n", ws->protocol==TCP?"tcp":"udp", ws->name);
				ws->error = true;
				connect_comms_nomutex(ws);
				continue; // try to send again
			}
		}
		return res;
	}
}

int send_comms(struct comms_workspace * ws, const char * data, int len) {
	int res = check_error(ws);
	if (res < 0) return res;
	pthread_mutex_lock(ws->mutex);
	res = send_comms_nomutex(ws, data, len);
	pthread_mutex_unlock(ws->mutex);
	return res;
}

static int recv_comms_nomutex(struct comms_workspace * ws, char * buf, int len, unsigned long timeout) {
	int bytes;
	int res = check_error(ws);
	if (res < 0) return res;
	int res_select;
	res_select = wait_for_read_ready(ws->socket, timeout);
	if (res_select == 0) {
		pdebug("comms %s %s: no data on socket %s:%d\n", ws->protocol==TCP?"tcp":"udp", ws->name, ws->remote_ip, ws->port);
		return -1; // error code used on modbus
	}
	if (res_select < 0) {
		if (ws->protocol == TCP) perror("comms tcp: select");
		if (ws->protocol == UDP) perror("comms udp: select");
		ws->error = true;
		return -2;
	}
	bytes = -10;
	if (ws->protocol == TCP) bytes = recv(ws->socket, buf, len, 0);
	if (ws->protocol == UDP) bytes = recvfrom(ws->socket, buf, len, 0, NULL, NULL);
	if (bytes < 0) {
		if (ws->protocol == TCP) perror("comms tcp: recv");
		if (ws->protocol == UDP) perror("comms udp: recvfrom");
		ws->error = true;
		return -3;
	}
	if (bytes == 0 && res_select == 1) {
		pdebug("comms %s %s: recv_comms got 0 bytes. select returned %d\n", ws->protocol==TCP?"tcp":"udp", ws->name, res_select);
		ws->error = true;
		return -1; // error code used on modbus
	}
	return bytes;
}

int recv_comms(struct comms_workspace * ws, char * buf, int len, unsigned long timeout) {
	int res = check_error(ws);
	if (res < 0) return res;
	pthread_mutex_lock(ws->mutex);
	res = recv_comms_nomutex(ws, buf, len, timeout);
	pthread_mutex_unlock(ws->mutex);
	return res;
}

static int recv_until_comms_nomutex(struct comms_workspace * ws, char * buf, int length, char until_char, unsigned long timeout) {
	char c;
	int res;
	int len;
	res = check_error(ws);
	if (res < 0) return res;
	len = 0;
	while (true) {
		//pdebug("comms recv_until %s %s: i=%d, length=%d, got=%d\n", ws->protocol==TCP?"tcp":"udp", ws->name, i, length, len);
		res = wait_for_read_ready(ws->socket, timeout);
		/*while (res==0 && i<timeout/100) {
			//pdebug(micros());
			//pdebug(" waiting for 100us\n");
			usleep(100);
			i++;
		}
		if (i>=timeout/100) {*/
		if (res == 0) {
			pdebug("comms recv_until %s %s: timeout\n", ws->protocol==TCP?"tcp":"udp", ws->name);
			return -1;
		}
		if (res == -1) {
			pdebug("comms recv_until %s %s: error checking input buffer\n", ws->protocol==TCP?"tcp":"udp", ws->name);
			ws->error = true;
			return -4;
		}
		res = recv_comms_nomutex(ws, &c, 1, 0);
		if (res == 0) {
			pdebug("comms recv_until %s %s: recv_comms error\n", ws->protocol==TCP?"tcp":"udp", ws->name);
			ws->error = true;
			return -2;
		}
		if (res<0) {
			pdebug("comms recv_until %s %s: recv_comms error\n", ws->protocol==TCP?"tcp":"udp", ws->name);
			ws->error = true;
			return -3;
		}
		buf[len] = c;
		len++;
		/*
		pdebug("comms recv_until %s %s: got %d bytes: '", ws->protocol==TCP?"tcp":"udp", ws->name, len);
		for (i=0; i<len; i++) pdebug("%c", buf[i]>=32 ? buf[i] : '.');
		pdebug("'\n");
		pdebug("comms recv_until %s %s: got %d bytes: '", ws->protocol==TCP?"tcp":"udp", ws->name, len);
		for (i=0; i<len; i++) pdebug("%02d ", buf[i]);
		pdebug("'\n");
		*/
		if (c == until_char || len==length) {
			return len;
		}
	}
}

int recv_until_comms(struct comms_workspace * ws, char * buf, int length, char until_char, unsigned long timeout) {
	pthread_mutex_lock(ws->mutex);
	int res = recv_until_comms_nomutex(ws, buf, length, until_char, timeout);
	pthread_mutex_unlock(ws->mutex);
	return res;
}

struct comms_s_workspace * init_s_comms(enum comms_protocol proto, int port) {
	struct comms_s_workspace * ws = (struct comms_s_workspace *) malloc(sizeof(struct comms_s_workspace));
	memset(ws, 0, sizeof(struct comms_s_workspace));
	//memset(&ws->server_addr, 0, sizeof(struct sockaddr_in)); // redundant if right after memset(ws,...)
	ws->protocol = proto;
	ws->port = port;
	ws->server_addr.sin_family = AF_INET;
	ws->server_addr.sin_addr.s_addr = INADDR_ANY;
	ws->server_addr.sin_port = htons(port);
	ws->server_socket = -1;
	ws->error = false;
	ws->nb_client_sockets = 1;
	ws->client_sockets = (int *) malloc(ws->nb_client_sockets*sizeof(int));
	ws->client_sockets[0] = -1;
	ws->mutex = (pthread_mutex_t *) malloc(sizeof(pthread_mutex_t));
	ws->fdset = (fd_set *) malloc(sizeof(fd_set));
	return ws;
}

void free_s_comms(struct comms_s_workspace * ws) {
	int i;
	for (i=0; i<ws->nb_client_sockets; i++) if (ws->client_sockets[i] != -1) close(ws->client_sockets[i]);
	free(ws->client_sockets);
	free(ws->mutex);
	free(ws->fdset);
	free(ws);
}

void print_clients(struct comms_s_workspace * ws) {
	int i;
	for (i=0; i<ws->nb_client_sockets; i++) {
		pdebug("comms %s: client i=%d, fd=%d\n", ws->protocol==TCP?"tcp":"udp", i, ws->client_sockets[i]);
	}
}

int connect_s_comms(struct comms_s_workspace * ws) {
	int res;
	// socket != -1 XOR error
	if ((ws->server_socket != -1) != (ws->error)) close(ws->server_socket);
	if (ws->protocol == TCP) ws->server_socket = socket(AF_INET, SOCK_STREAM, 0);
	if (ws->protocol == UDP) ws->server_socket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
	if (ws->server_socket == -1) {
		perror("comms: server socket");
		ws->error = true;
		return -1;
	}
	setsockopt(ws->server_socket, SOL_SOCKET, SO_REUSEADDR, &(int){1}, sizeof(int));
	res = bind(ws->server_socket, (struct sockaddr *) &ws->server_addr, sizeof(struct sockaddr));
	if (res < 0) {
		perror("comms: server bind");
		ws->error = true;
		return -1;
	}
	if (ws->protocol == TCP) {
		res = listen(ws->server_socket, BACKLOG_SERVER);
		if (res < 0) {
			perror("comms: server listen");
			ws->error = true;
			return -2;
		}
	}
	return 0;
}

void add_client(struct comms_s_workspace * ws, int client_socket) {
	int i;
	pthread_mutex_lock(ws->mutex);
	//pdebug("add_client %d. BEFORE:\n", client_socket);
	//print_clients(ws);
	for (i=0; i<ws->nb_client_sockets; i++) {
		if (ws->client_sockets[i] == -1) {
			ws->client_sockets[i] = client_socket;
			i++;
			break;
		}
	}
	if (ws->client_sockets[i-1] != client_socket) {
		ws->nb_client_sockets += 1;
		ws->client_sockets = realloc(ws->client_sockets, ws->nb_client_sockets*sizeof(int));
		ws->client_sockets[ws->nb_client_sockets-1] = client_socket;
	}
	//pdebug("add_client. AFTER:\n");
	//print_clients(ws);
	pthread_mutex_unlock(ws->mutex);
}

void remove_client_s_comms(struct comms_s_workspace * ws, int client_socket) {
	int i;
	pthread_mutex_lock(ws->mutex);
	//pdebug("remove_client_s_comms %d. BEFORE:\n", client_socket);
	//print_clients(ws);
	for (i=0; i<ws->nb_client_sockets; i++) {
		if (ws->client_sockets[i] == client_socket) {
			//pdebug("closing i=%d fd=%d\n", i, ws->client_sockets[i]);
			close(ws->client_sockets[i]);
			ws->client_sockets[i] = -1;
			break;
		}
	}
	//pdebug("remove_client_s_comms. AFTER:\n");
	//print_clients(ws);
	pthread_mutex_unlock(ws->mutex);
}

void * accept_incoming_thread(void * workspace) {
	struct comms_s_workspace * ws = (struct comms_s_workspace *) workspace;
	int res;
	struct sockaddr client_addr;
	socklen_t client_addr_len;
	int client_socket;
	while (1) {
		res = wait_for_read_ready(ws->server_socket, 1000000);
		if (res <= 0) continue;
		client_socket = accept(ws->server_socket, &client_addr, &client_addr_len);
		if (client_socket == -1) {
			perror("comms: server accept");
			continue;
		}
		add_client(ws, client_socket);
	}
	return NULL;
}

int listen_s_comms(struct comms_s_workspace * ws) {
	int res;
	pthread_t thread;
	res = pthread_mutex_init(ws->mutex, NULL);
	if (res != 0) {
		perror("comms: pthread_mutex_init");
		return -1;
	}
	res = pthread_create(&thread, NULL, accept_incoming_thread, (void *) ws);
	if (res != 0) {
		perror("comms: pthread_create accept_incoming");
		return -2;
	}
	return 0;
}

int get_client_comms(struct comms_s_workspace * ws) {
	int res;
	int i, j;
	res = wait_for_read_readies(ws->client_sockets, ws->nb_client_sockets, ws->fdset, ws->mutex, 1000000);
	if (res <= 0) return -1;
	pthread_mutex_lock(ws->mutex);
	for (i=0; i<ws->nb_client_sockets; i++) {
		j = (ws->last_client_checked + i + 1) % ws->nb_client_sockets;
		if (ws->client_sockets[j]!=-1 && FD_ISSET(ws->client_sockets[j], ws->fdset)) {
			ws->last_client_checked = j;
			pthread_mutex_unlock(ws->mutex);
			return ws->client_sockets[j];
		}
	}
	pthread_mutex_unlock(ws->mutex);
	return -1;
}

int recv_s_comms(struct comms_s_workspace * ws, char * buf, int len, int timeout) {
	int res;
	if (ws == NULL) return -1;
	if (ws->error) {
		res = connect_s_comms(ws);
		if (res < 0) return res;
	}
	if (ws->protocol != UDP) return -3;
	res = wait_for_read_ready(ws->server_socket, timeout);
	if (res <= 0) {
		pdebug("comms %s: no data on server socket port %d\n", ws->protocol==TCP?"tcp":"udp", ws->port);
		return res;
	}
	res = -10;
	if (ws->protocol == UDP) res = recvfrom(ws->server_socket, buf, len, 0, NULL, NULL);
	if (res < 0) {
		perror("comms udp: recvfrom");
		ws->error = true;
	}
	return res;
}

