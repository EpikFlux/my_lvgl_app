#ifndef UART_LINK_H
#define UART_LINK_H

#include "driver/uart.h"

void uart_link_start(int rx_gpio, int baudrate);

#endif