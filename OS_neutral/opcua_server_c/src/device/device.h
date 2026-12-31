/*
 * What the device offers through OPC UA. To adapt the server, change device.c, and here the names;
 * nothing else.
 */
#ifndef DEVICE_H
#define DEVICE_H

#include "nodes.h"

#define DEVICE_NAMESPACE "http://my-organisation.example/tankcontroller"      /* a URI of your own: with it your ids are unique */
#define APPLICATION_ID "tankcontroller"      /* the application URI is urn:<host>:<this>; different for two servers on one computer */
#define APPLICATION_NAME "Tank Controller"
#define PRODUCT_URI "http://my-organisation.example/ua/tankcontroller"
#define MANUFACTURER "my-organisation"
#define ORGANIZATION "my-organisation"        /* who runs the server; in the certificate, no comma */
#define SOFTWARE_VERSION "0.3"

extern const NODE_T deviceNodes[];
extern const uint32_t deviceNodeCount;

/* Called before the values of a request are read: get them from the hardware here. It must not
 * wait. All values of one request are read after one call, so they belong together. */
void updateDevice(void);

#endif
