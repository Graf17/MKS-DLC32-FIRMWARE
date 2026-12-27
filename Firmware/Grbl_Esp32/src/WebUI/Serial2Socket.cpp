/*
  Serial2Socket.cpp -  serial 2 socket functions class

  Copyright (c) 2014 Luc Lebosse. All rights reserved.

  This library is free software; you can redistribute it and/or
  modify it under the terms of the GNU Lesser General Public
  License as published by the Free Software Foundation; either
  version 2.1 of the License, or (at your option) any later version.

  This library is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
  Lesser General Public License for more details.

  You should have received a copy of the GNU Lesser General Public
  License along with this library; if not, write to the Free Software
  Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
*/

#include "../Grbl.h"

#if defined(ENABLE_WIFI) && defined(ENABLE_HTTP)

#    include "Serial2Socket.h"
#    include "WebServer.h"
#    include <WebSocketsServer.h>
#    include <WiFi.h>

namespace WebUI {
    Serial_2_Socket Serial2Socket;
    static portMUX_TYPE socket_rx_mux = portMUX_INITIALIZER_UNLOCKED;
    static portMUX_TYPE socket_tx_mux = portMUX_INITIALIZER_UNLOCKED;

    Serial_2_Socket::Serial_2_Socket() {
        _web_socket   = NULL;
        _TXbufferSize = 0;
        _RXbufferSize = 0;
        _RXbufferpos  = 0;
    }

    void Serial_2_Socket::begin(long speed) {
        lockSocketServer();
        portENTER_CRITICAL(&socket_rx_mux);
        _TXbufferSize = 0;
        _RXbufferSize = 0;
        _RXbufferpos  = 0;
        portEXIT_CRITICAL(&socket_rx_mux);
        unlockSocketServer();
    }

    void Serial_2_Socket::end() {
        lockSocketServer();
        portENTER_CRITICAL(&socket_rx_mux);
        _TXbufferSize = 0;
        _RXbufferSize = 0;
        _RXbufferpos  = 0;
        portEXIT_CRITICAL(&socket_rx_mux);
        unlockSocketServer();
    }

    long Serial_2_Socket::baudRate() { return 0; }

    bool Serial_2_Socket::attachWS(WebSocketsServer* web_socket) {
        lockSocketServer();
        if (web_socket) {
            _web_socket   = web_socket;
            _TXbufferSize = 0;
            unlockSocketServer();
            return true;
        }
        unlockSocketServer();
        return false;
    }

    bool Serial_2_Socket::detachWS() {
        lockSocketServer();
        _web_socket = NULL;
        unlockSocketServer();
        return true;
    }

    Serial_2_Socket::operator bool() const { return true; }

    int Serial_2_Socket::available() {
        portENTER_CRITICAL(&socket_rx_mux);
        int size = _RXbufferSize;
        portEXIT_CRITICAL(&socket_rx_mux);
        return size;
    }

    size_t Serial_2_Socket::write(uint8_t c) { return write(&c, 1); }

    // Called from the motion task, so it must never wait for the network: it only buffers.
    // handle_flush() sends from the socket task. Output is dropped if the socket is stuck.
    size_t Serial_2_Socket::write(const uint8_t* buffer, size_t size) {
        if ((buffer == NULL) || (!_web_socket)) {
            return 0;
        }

#    if defined(ENABLE_SERIAL2SOCKET_OUT)
        portENTER_CRITICAL(&socket_tx_mux);
        if (_TXbufferSize == 0) {
            _lastflush = millis();
        }
        if (_TXbufferSize + size <= TXBUFFERSIZE) {
            memcpy(_TXbuffer + _TXbufferSize, buffer, size);
            _TXbufferSize += size;
        }
        portEXIT_CRITICAL(&socket_tx_mux);
#    endif
        return size;
    }

    int Serial_2_Socket::peek(void) {
        portENTER_CRITICAL(&socket_rx_mux);
        int value = -1;
        if (_RXbufferSize > 0) {
            value = _RXbuffer[_RXbufferpos];
        }
        portEXIT_CRITICAL(&socket_rx_mux);
        return value;
    }

    bool Serial_2_Socket::push(const char* data) {
#    if defined(ENABLE_SERIAL2SOCKET_IN)
        int data_size = strlen(data);
        portENTER_CRITICAL(&socket_rx_mux);
        if ((data_size + _RXbufferSize) <= RXBUFFERSIZE) {
            int current = _RXbufferpos + _RXbufferSize;
            if (current >= RXBUFFERSIZE) {
                current = current - RXBUFFERSIZE;
            }

            for (int i = 0; i < data_size; i++) {
                if (current > (RXBUFFERSIZE - 1)) {
                    current = 0;
                }
                _RXbuffer[current] = data[i];
                current++;
            }

            _RXbufferSize += strlen(data);
            portEXIT_CRITICAL(&socket_rx_mux);
            return true;
        }
        portEXIT_CRITICAL(&socket_rx_mux);
        return false;
#    else
        return true;
#    endif
    }

    int Serial_2_Socket::read(void) {
        portENTER_CRITICAL(&socket_rx_mux);
        int value = -1;
        if (_RXbufferSize > 0) {
            value = _RXbuffer[_RXbufferpos];
            _RXbufferpos++;

            if (_RXbufferpos > (RXBUFFERSIZE - 1)) {
                _RXbufferpos = 0;
            }
            _RXbufferSize--;
        }
        portEXIT_CRITICAL(&socket_rx_mux);
        return value;
    }

    void Serial_2_Socket::handle_flush() {
        if (_TXbufferSize >= FLUSHSIZE || (_TXbufferSize > 0 && (millis() - _lastflush) > FLUSHTIMEOUT)) {
            flush();
        }
    }

    void Serial_2_Socket::flush(void) {
        static uint8_t out[TXBUFFERSIZE];
        lockSocketServer();
        portENTER_CRITICAL(&socket_tx_mux);
        size_t size = _TXbufferSize;
        memcpy(out, _TXbuffer, size);
        _TXbufferSize = 0;
        _lastflush    = millis();
        portEXIT_CRITICAL(&socket_tx_mux);
        if (_web_socket && size > 0) {
            _web_socket->broadcastBIN(out, size);
        }
        unlockSocketServer();
    }

    Serial_2_Socket::~Serial_2_Socket() {
        if (_web_socket) {
            detachWS();
        }
        _TXbufferSize = 0;
        _RXbufferSize = 0;
        _RXbufferpos  = 0;
    }
}
#endif  // ENABLE_WIFI
