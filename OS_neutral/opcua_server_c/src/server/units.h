/*
 * Units for the values of the device: .unit = UNIT_BAR at the end of a line of the table.
 * Another one is UNIT(code, symbol, name). The code is that of UNECE Recommendation 20; the OPC Foundation has
 * the whole list, UNECE_to_OPCUA.csv. By the code a client knows the unit in every language. For a unit that
 * is not in the list the code is NULL.
 */
#ifndef UNITS_H
#define UNITS_H

typedef struct {
    const char *code;           /* 1 to 3 characters */
    const char *symbol;         /* what clients show behind the value */
    const char *name;
} UNIT_T;

#define UNIT(code, symbol, name) (&(const UNIT_T){ (code), (symbol), (name) })

/* electricity */
#define UNIT_VOLT UNIT("VLT", "V", "volt")
#define UNIT_MILLIVOLT UNIT("2Z", "mV", "millivolt")
#define UNIT_AMPERE UNIT("AMP", "A", "ampere")
#define UNIT_MILLIAMPERE UNIT("4K", "mA", "milliampere")
#define UNIT_OHM UNIT("OHM", "\xE2\x84\xA6", "ohm")
#define UNIT_HERTZ UNIT("HTZ", "Hz", "hertz")
#define UNIT_WATT UNIT("WTT", "W", "watt")
#define UNIT_KILOWATT UNIT("KWT", "kW", "kilowatt")
#define UNIT_KILOWATT_HOUR UNIT("KWH", "kW\xC2\xB7h", "kilowatt hour")
/* temperature and pressure */
#define UNIT_DEGREE_CELSIUS UNIT("CEL", "\xC2\xB0" "C", "degree Celsius")
#define UNIT_PASCAL UNIT("PAL", "Pa", "pascal")
#define UNIT_MILLIBAR UNIT("MBR", "mbar", "millibar")
#define UNIT_BAR UNIT("BAR", "bar", "bar [unit of pressure]")
/* flow and volume */
#define UNIT_CUBIC_METRE_PER_HOUR UNIT("MQH", "m\xC2\xB3/h", "cubic metre per hour")
#define UNIT_LITRE_PER_MINUTE UNIT("L2", "l/min", "litre per minute")
#define UNIT_LITRE_PER_SECOND UNIT("G51", "l/s", "litre per second")
#define UNIT_LITRE UNIT("LTR", "l", "litre")
#define UNIT_CUBIC_METRE UNIT("MTQ", "m\xC2\xB3", "cubic metre")
/* others */
#define UNIT_PERCENT UNIT("P1", "%", "percent")         /* the list has the symbol "% or pct" */
#define UNIT_MILLIMETRE UNIT("MMT", "mm", "millimetre")
#define UNIT_METRE UNIT("MTR", "m", "metre")
#define UNIT_KILOGRAM UNIT("KGM", "kg", "kilogram")
#define UNIT_REVOLUTIONS_PER_MINUTE UNIT("RPM", "r/min", "revolutions per minute")
#define UNIT_SECOND UNIT("SEC", "s", "second [unit of time]")
#define UNIT_MINUTE UNIT("MIN", "min", "minute [unit of time]")
#define UNIT_HOUR UNIT("HUR", "h", "hour")

#endif
