#ifndef UDP_TELEMETRY_H
#define UDP_TELEMETRY_H

#include <stdint.h>

typedef struct
{
    uint8_t motor_id;
    uint32_t sequence;
    float position;
    float velocity;
    float torque;
    int8_t temperature;
    uint8_t fault;
} UdpTelemetryPacket;

int udp_telemetry_open(const char *destination_ip, uint16_t port);

int udp_telemetry_send(const UdpTelemetryPacket *packet);

void udp_telemetry_close(void);

#endif