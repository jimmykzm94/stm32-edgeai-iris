//
//  SerialPort.swift
//  SerialReadGUI
//
//  Created by Jimmy Kueh on 09/01/2025.
//

import Foundation

class SerialPort {
    private var portName: String
    private var baudRate: Int
    private var timeout: Int
    
    init(portName: String, baudRate: Int, timeout: Int) {
        self.portName = portName
        self.baudRate = baudRate
        self.timeout = timeout
    }
    
    deinit {
        if isOpen() {
            close()
        }
    }
    
    /// Opens the serial port.
    func open() -> Bool {
        return serial_open(portName, Int32(baudRate), Int32(timeout))
    }
    
    /// Checks if the serial port is open.
    func isOpen() -> Bool {
        return serial_isOpen()
    }
    
    /// Writes a message to the serial port.
    func write(_ message: String) -> Bool {
        return message.withCString { cString in
            serial_write(cString)
        }
    }
    
    /// Reads a line from the serial port.
    func readLine() -> String? {
        var buffer = [CChar](repeating: 0, count: 256)
        guard serial_readLine(&buffer) else {
            return nil
        }
        return String(cString: buffer)
    }
    
    /// Flushes both input and output buffers.
    func flushInOut() {
        serial_flushInOut()
    }
    
    /// Flushes the input buffer.
    func flushIn() {
        serial_flushIn()
    }
    
    /// Flushes the output buffer.
    func flushOut() {
        serial_flushOut()
    }
    
    /// Closes the serial port.
    func close() {
        serial_close()
    }
}
