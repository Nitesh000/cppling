// The header of the sensor's maker. Not ours, and not pretty.
#ifndef VENDOR_SENSOR_HPP
#define VENDOR_SENSOR_HPP

#define SENSOR_SCALE 100
#define SENSOR_BUFFER 512

struct VendorSensor {
    int raw = 0;
    char driver_buffer[SENSOR_BUFFER] = {};
};

#endif
