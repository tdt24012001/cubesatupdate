#!/usr/bin/env node

/*
 * ARDUINO SERIAL BRIDGE
 * =====================
 * 
 * Cầu nối giữa Arduino (Serial) và Web Dashboard (WebSocket)
 * 
 * Cài đặt:
 *   npm install serialport ws
 * 
 * Chạy:
 *   node arduino-bridge.js
 * 
 * Hoặc:
 *   node arduino-bridge.js COM3 115200 8080
 */

const { SerialPort } = require('serialport');
const { ReadlineParser } = require('@serialport/parser-readline');
const WebSocket = require('ws');

// ========== CONFIGURATION ==========
const SERIAL_PORT = process.argv[2] || 'COM3';  // Windows: COM3, Linux: /dev/ttyUSB0
const BAUD_RATE = parseInt(process.argv[3]) || 115200;
const WS_PORT = parseInt(process.argv[4]) || 8080;

let serialPort;
let parser;
let wsClients = new Set();

// ========== SERIAL PORT SETUP ==========
function initSerial() {
  console.log('\n========================================');
  console.log('ARDUINO SERIAL BRIDGE');
  console.log('========================================');
  console.log(`Serial Port: ${SERIAL_PORT}`);
  console.log(`Baud Rate:   ${BAUD_RATE}`);
  console.log(`WebSocket:   ws://localhost:${WS_PORT}`);
  console.log('========================================\n');

  try {
    serialPort = new SerialPort({
      path: SERIAL_PORT,
      baudRate: BAUD_RATE,
      autoOpen: false
    });

    parser = serialPort.pipe(new ReadlineParser({ delimiter: '\n' }));

    serialPort.open((err) => {
      if (err) {
        console.error('[ERROR] Failed to open serial port:', err.message);
        console.log('\nAvailable ports:');
        listSerialPorts();
        process.exit(1);
      }

      console.log('[SERIAL] Connected to Arduino ✓');
      
      // Send ping to Arduino
      setTimeout(() => {
        serialPort.write('PING\n');
      }, 2000);
    });

    // Nhận dữ liệu từ Arduino
    parser.on('data', (data) => {
      const message = data.trim();
      console.log(`[ARDUINO → WEB] ${message}`);
      
      // Broadcast tới tất cả WebSocket clients
      wsClients.forEach((ws) => {
        if (ws.readyState === WebSocket.OPEN) {
          ws.send(message);
        }
      });
    });

    serialPort.on('error', (err) => {
      console.error('[SERIAL ERROR]', err.message);
    });

    serialPort.on('close', () => {
      console.log('[SERIAL] Connection closed');
    });

  } catch (error) {
    console.error('[ERROR]', error.message);
    process.exit(1);
  }
}

// ========== WEBSOCKET SERVER SETUP ==========
function initWebSocket() {
  const wss = new WebSocket.Server({ port: WS_PORT });

  wss.on('listening', () => {
    console.log(`[WEBSOCKET] Server started on ws://localhost:${WS_PORT} ✓`);
    console.log('\n[INFO] Waiting for Web Dashboard connection...\n');
  });

  wss.on('connection', (ws, req) => {
    const clientIp = req.socket.remoteAddress;
    console.log(`[WEB] Client connected from ${clientIp}`);
    
    wsClients.add(ws);

    // Gửi welcome message
    ws.send('[BRIDGE] Connected to Arduino Serial Bridge');

    // Nhận dữ liệu từ Web Dashboard
    ws.on('message', (message) => {
      const cmd = message.toString().trim();
      console.log(`[WEB → ARDUINO] ${cmd}`);
      
      // Gửi tới Arduino
      if (serialPort && serialPort.isOpen) {
        serialPort.write(cmd + '\n');
      } else {
        console.error('[ERROR] Serial port not open');
        ws.send('[ERROR] Serial port not connected');
      }
    });

    ws.on('close', () => {
      console.log('[WEB] Client disconnected');
      wsClients.delete(ws);
    });

    ws.on('error', (error) => {
      console.error('[WEB ERROR]', error.message);
      wsClients.delete(ws);
    });
  });

  wss.on('error', (error) => {
    console.error('[WEBSOCKET ERROR]', error.message);
  });
}

// ========== LIST AVAILABLE SERIAL PORTS ==========
async function listSerialPorts() {
  try {
    const { SerialPort } = require('serialport');
    const ports = await SerialPort.list();
    
    if (ports.length === 0) {
      console.log('  No serial ports found');
    } else {
      ports.forEach((port) => {
        console.log(`  ${port.path}`);
        if (port.manufacturer) {
          console.log(`    Manufacturer: ${port.manufacturer}`);
        }
      });
    }
  } catch (error) {
    console.error('  Error listing ports:', error.message);
  }
}

// ========== GRACEFUL SHUTDOWN ==========
function shutdown() {
  console.log('\n\n[INFO] Shutting down...');
  
  if (serialPort && serialPort.isOpen) {
    serialPort.close(() => {
      console.log('[SERIAL] Port closed');
      process.exit(0);
    });
  } else {
    process.exit(0);
  }
}

process.on('SIGINT', shutdown);
process.on('SIGTERM', shutdown);

// ========== START ==========
initSerial();
initWebSocket();

// ========== KEEP ALIVE ==========
setInterval(() => {
  if (serialPort && serialPort.isOpen) {
    // Optional: Send periodic ping
    // serialPort.write('PING\n');
  }
}, 30000);
