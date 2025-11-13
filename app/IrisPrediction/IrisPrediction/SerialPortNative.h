//
//  SerialPortNative.h
//  SerialReadGUI
//
//  Created by Jimmy Kueh on 09/01/2025.
//

#ifndef SerialPortNative_h
#define SerialPortNative_h

#include <stdio.h>
#include <stdbool.h>

bool serial_open(const char *port_name, int baud_rate, int timeout);
bool serial_isOpen(void);

bool serial_write(const char *message);
bool serial_readLine(char *message);

void serial_flushInOut(void);
void serial_flushIn(void);
void serial_flushOut(void);

void serial_close(void);

#endif /* SerialPortNative_h */
