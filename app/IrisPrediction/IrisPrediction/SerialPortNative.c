//
//  SerialPortNative.c
//  SerialReadGUI
//
//  Created by Jimmy Kueh on 09/01/2025.
//

#include "SerialPortNative.h"
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>

int serial_fd = -1;
int serial_milliTimeout;

bool serial_open(const char *port_name, int baud_rate, int timeout) {
  // Check port_name
  if (port_name == NULL || strlen(port_name) == 0) {
    fprintf(stderr, "Invalid port name\n");
    return false;
  }

  // Check baudrate
  if (baud_rate != B9600 && baud_rate != B19200 && baud_rate != B115200) {
    fprintf(stderr, "Invalid baud rate\n");
    return false;
  }

  // Check timeout
  if (timeout < 0) {
    fprintf(stderr, "Invalid timeout\n");
    return false;
  }
  serial_milliTimeout = timeout * 1000;

  // Open serial port
  serial_fd = open(port_name, O_RDWR | O_NOCTTY | O_SYNC);
  if (serial_fd < 0) {
    perror("Failed to open serial port");
    return false;
  }
    
    // Flush
    serial_flushInOut();

  // Configure serial port
  struct termios tty;
  memset(&tty, 0, sizeof(tty));
  if (tcgetattr(serial_fd, &tty) != 0) {
    perror("Error from tcgetattr");
    close(serial_fd);
    return false;
  }

  // Set baud rate
  cfsetospeed(&tty, baud_rate);
  cfsetispeed(&tty, baud_rate);

  // Set other serial port parameters
  tty.c_cflag &= ~PARENB;        // No parity
  tty.c_cflag &= ~CSTOPB;        // 1 stop bit
  tty.c_cflag &= ~CSIZE;         // Clear data size bits
  tty.c_cflag |= CS8;            // 8 bits per byte
  tty.c_cflag &= ~CRTSCTS;       // Disable hardware flow control
  tty.c_cflag |= CREAD | CLOCAL; // Turn on receiver and ignore control lines

  // Set input mode (non-canonical, no echo)
  tty.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG);

  // Set minimum characters to 0 to return if no data is available
  tty.c_cc[VMIN] = 0;

  // Set timeout (0.1 seconds)
  tty.c_cc[VTIME] = 1;

  // Apply settings
  if (tcsetattr(serial_fd, TCSANOW, &tty) != 0) {
    perror("Error from tcsetattr");
    close(serial_fd);
    return false;
  }

  return true;
}

bool serial_isOpen(void) { return serial_fd >= 0; }

bool serial_write(const char *message) {
  if (serial_fd < 0) {
    fprintf(stderr, "Serial port not open\n");
    return false;
  }

  long num_bytes = write(serial_fd, message, strlen(message));
  if (num_bytes < 0) {
    perror("Error writing to serial port");
    return false;
  }

  if (num_bytes != strlen(message)) {
    fprintf(stderr, "Mismatch in number of bytes written\n");
    return false;
  }

  return true;
}

bool serial_readLine(char *message) {
  if (serial_fd == -1) {
    fprintf(stderr, "The port is closed\n");
    return false;
  }

  char buffer;
  int timeout = 0;
  int buffer_index = 0;

  while (timeout < serial_milliTimeout) {
      if (serial_fd < 0) {
        fprintf(stderr, "The port is closed\n");
        return false;
      }
    long bytes_read = read(serial_fd, &buffer, 1);
    if (bytes_read > 0) {
      if (buffer == '\n') {
        message[buffer_index] = '\0';
        return true;
      }
      message[buffer_index++] = buffer;
      continue;
    } else if (bytes_read < 0) {
      perror("Error reading from serial port");
      return false;
    }
    timeout += 100;
  }

  // Timeout
  fprintf(stderr, "Timeout\n");
  return false;
}

void serial_flushInOut(void) {
  if (serial_fd < 0) {
    fprintf(stderr, "Serial port not open\n");
    return;
  }

  tcflush(serial_fd, TCIOFLUSH);
}

void serial_flushIn(void) {
  if (serial_fd < 0) {
    fprintf(stderr, "Serial port not open\n");
    return;
  }

  tcflush(serial_fd, TCIFLUSH);
}

void serial_flushOut(void) {
  if (serial_fd < 0) {
    fprintf(stderr, "Serial port not open\n");
    return;
  }

  tcflush(serial_fd, TCOFLUSH);
}

void serial_close(void) {
  if (serial_fd < 0) {
    fprintf(stderr, "Serial port not open\n");
    return;
  }
    
  close(serial_fd);
  serial_fd = -1;
}
