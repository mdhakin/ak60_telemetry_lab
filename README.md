# AK60 Telemetry Lab

A standalone SocketCAN utility for decoding CubeMars AK-series MIT-mode telemetry.

## Purpose

This project exists to understand and validate the CAN telemetry produced by CubeMars AK-series actuators.

It is intentionally independent of Aries-Link and Aries-Vector.

The goal is to provide a reusable decoder that can later be integrated into larger robotics projects.

## Features

- SocketCAN interface
- MIT-mode telemetry decoder
- Position
- Velocity
- Torque estimate
- Temperature
- Fault decoding

## Hardware

- CubeMars AK60 v1
- Raspberry Pi
- SocketCAN
- CAN bus @ 1 Mbps

## Build

```bash
make