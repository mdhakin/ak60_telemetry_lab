#include "udp_telemetry.h"

#include <arpa/inet.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

static int udp_socket = -1;
static struct sockaddr_in destination;

int udp_telemetry_open(const char *destination_ip, uint16_t port)
{
    if (destination_ip == NULL)
    {
        return -1;
    }

    udp_socket = socket(AF_INET, SOCK_DGRAM, 0);
    if (udp_socket < 0)
    {
        perror("socket");
        return -1;
    }

    memset(&destination, 0, sizeof(destination));
    destination.sin_family = AF_INET;
    destination.sin_port = htons(port);

    if (inet_pton(AF_INET, destination_ip, &destination.sin_addr) != 1)
    {
        fprintf(stderr, "Invalid destination IP: %s\n", destination_ip);

        close(udp_socket);
        udp_socket = -1;

        return -1;
    }

    return 0;
}

int udp_telemetry_send(const UdpTelemetryPacket *packet)
{
    if (udp_socket < 0 || packet == NULL)
    {
        return -1;
    }

    ssize_t bytes_sent = sendto(
        udp_socket,
        packet,
        sizeof(*packet),
        0,
        (struct sockaddr *)&destination,
        sizeof(destination));

    if (bytes_sent != (ssize_t)sizeof(*packet))
    {
        perror("sendto");
        return -1;
    }

    return 0;
}

void udp_telemetry_close(void)
{
    if (udp_socket >= 0)
    {
        close(udp_socket);
        udp_socket = -1;
    }
}