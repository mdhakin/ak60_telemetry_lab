#include "ak60_telemetry.h"
#include "udp_telemetry.h"

#include <errno.h>
#include <linux/can.h>
#include <linux/can/raw.h>
#include <net/if.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>

static volatile sig_atomic_t keep_running = 1;

static void handle_signal(int signal_number)
{
    (void)signal_number;
    keep_running = 0;
}

static int open_can_socket(const char *interface_name)
{
    const int socket_fd = socket(PF_CAN, SOCK_RAW, CAN_RAW);

    if (socket_fd < 0)
    {
        perror("socket");
        return -1;
    }

    struct ifreq interface_request;
    memset(&interface_request, 0, sizeof(interface_request));

    if (strlen(interface_name) >= IFNAMSIZ)
    {
        fprintf(stderr, "CAN interface name is too long: %s\n", interface_name);
        close(socket_fd);
        return -1;
    }

    strncpy(
        interface_request.ifr_name,
        interface_name,
        IFNAMSIZ - 1);

    if (ioctl(socket_fd, SIOCGIFINDEX, &interface_request) < 0)
    {
        perror("ioctl SIOCGIFINDEX");
        close(socket_fd);
        return -1;
    }

    /*
     * Accept only standard CAN IDs 3 and 4.
     */
    struct can_filter filters[2];

    filters[0].can_id = 3U;
    filters[0].can_mask = CAN_SFF_MASK;

    filters[1].can_id = 4U;
    filters[1].can_mask = CAN_SFF_MASK;

    if (setsockopt(
            socket_fd,
            SOL_CAN_RAW,
            CAN_RAW_FILTER,
            filters,
            sizeof(filters)) < 0)
    {
        perror("setsockopt CAN_RAW_FILTER");
        close(socket_fd);
        return -1;
    }

    struct sockaddr_can address;
    memset(&address, 0, sizeof(address));

    address.can_family = AF_CAN;
    address.can_ifindex = interface_request.ifr_ifindex;

    if (bind(
            socket_fd,
            (struct sockaddr *)&address,
            sizeof(address)) < 0)
    {
        perror("bind");
        close(socket_fd);
        return -1;
    }

    return socket_fd;
}

int main(int argc, char **argv)
{
    const char *interface_name = "can0";

    if (argc > 1)
    {
        interface_name = argv[1];
    }

    signal(SIGINT, handle_signal);
    signal(SIGTERM, handle_signal);

    const int can_socket = open_can_socket(interface_name);

    if (can_socket < 0)
    {
        return EXIT_FAILURE;
    }

    printf("AK60 telemetry monitor\n");
    printf("Interface: %s\n", interface_name);
    printf("Listening for motor IDs 3 and 4...\n");
    printf("Press Ctrl+C to stop.\n\n");

    if (udp_telemetry_open("192.168.1.194", 5005) != 0)
    {
        fprintf(stderr, "Failed to open UDP telemetry\n");
    }
    uint32_t sequence = 0;
    while (keep_running)
    {
        struct can_frame frame;

        const ssize_t bytes_read = read(
            can_socket,
            &frame,
            sizeof(frame));

        if (bytes_read < 0)
        {
            if (errno == EINTR)
            {
                continue;
            }

            perror("read");
            close(can_socket);
            return EXIT_FAILURE;
        }

        if ((size_t)bytes_read != sizeof(frame))
        {
            fprintf(
                stderr,
                "Incomplete CAN frame: read %zd bytes\n",
                bytes_read);

            continue;
        }

        if ((frame.can_id & CAN_EFF_FLAG) != 0U ||
            (frame.can_id & CAN_RTR_FLAG) != 0U ||
            (frame.can_id & CAN_ERR_FLAG) != 0U)
        {
            continue;
        }

        const uint32_t can_id =
            frame.can_id & CAN_SFF_MASK;

        ak60_telemetry_t telemetry;

        if (!ak60_decode_telemetry(
                can_id,
                frame.data,
                frame.can_dlc,
                &telemetry))
        {
            continue;
        }

        printf(
            "motor=%u  "
            "position=%8.3f rad  "
            "velocity=%7.3f rad/s  "
            "torque=%7.3f Nm  "
            "temp=%d C  "
            "fault=%u (%s)\n",
            telemetry.motor_id,
            telemetry.position_rad,
            telemetry.velocity_rad_s,
            telemetry.torque_nm,
            telemetry.temperature_c,
            telemetry.fault_code,
            ak60_fault_string(telemetry.fault_code));

        UdpTelemetryPacket packet = {
            .motor_id = telemetry.motor_id,
            .sequence = sequence++,
            .position = telemetry.position_rad,
            .velocity = telemetry.velocity_rad_s,
            .torque = telemetry.torque_nm,
            .temperature = telemetry.temperature_c,
            .fault = telemetry.fault_code
        };

        udp_telemetry_send(&packet);

        fflush(stdout);
    }

    printf("\nStopping telemetry monitor.\n");

    close(can_socket);
    printf("\nStopping telemetry monitor.\n");

    udp_telemetry_close();
    close(can_socket);

    return EXIT_SUCCESS;
}