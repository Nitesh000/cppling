// A sensor library in the style of C, as you get it from a hardware vendor.
// Don't change it.

#pragma once

#include <cstdlib>
#include <cstring>

struct sensor;  // "opaque": users only ever see pointers to it

// Returns nullptr when nothing is connected to the port. Every sensor must be
// closed with sensor_close, exactly once.
sensor* sensor_open(int port);
void sensor_close(sensor* s);

// Reads the next value. Negative means the read failed.
int sensor_read(sensor* s);

// Returns text in memory from std::malloc. The caller must std::free it.
char* sensor_label(const sensor* s);

// For the tests.
int sensors_open_now();
int sensors_wrongly_closed();
void sensor_fail_after(int reads);
