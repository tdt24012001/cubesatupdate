/**
 * @file telemetry.ts
 * @description Định nghĩa kiểu dữ liệu, parser và mock generator cho telemetry packet từ CubeSat.
 *
 * Payload CSV format (theo thứ tự):
 *   TIME,ALTITUDE,TEMP,BAT_V,CURRENT,SYS_V,GPS_TIME,GPS_LAT,GPS_LON,GPS_ALT,GPS_SATS,
 *   ACC_X,ACC_Y,ACC_Z,GYO_X,GYO_Y,GYO_Z,PRES,HUMI,CO,PM
 */

/**
 * Cấu trúc một gói telemetry nhận được từ ESP32.
 *
 * Định dạng CSV (21 trường, phân cách bởi dấu phẩy):
 *   TIME,ALTITUDE,TEMP,BAT_V,CURRENT,SYS_V,GPS_TIME,GPS_LAT,GPS_LON,GPS_ALT,GPS_SATS,
 *   ACC_X,ACC_Y,ACC_Z,GYO_X,GYO_Y,GYO_Z,PRES,HUMI,CO,PM
 */
export interface TelemetryPacket {
  /** Thời gian UTC định dạng hh:mm:ss (string, ví dụ "14:30:05") */
  time: string

  /** Độ cao (m) */
  altitude: number

  /** Nhiệt độ (°C), độ phân giải 0.01°C */
  temp: number

  /** Điện áp pin (V), gốc đơn vị 0.01V */
  batVoltage: number

  /** Dòng điện tiêu thụ (mA) */
  current: number

  /** Điện áp hệ thống (V), gốc đơn vị 0.01V */
  sysVoltage: number

  /** Thời gian GPS UTC, độ phân giải 1 giây (string hh:mm:ss) */
  gpsTime: string

  /** Vĩ độ GPS (độ thập phân, Bắc), độ phân giải 0.0001° */
  gpsLat: number

  /** Kinh độ GPS (độ thập phân, Tây), độ phân giải 0.0001° */
  gpsLon: number

  /** Độ cao GPS so với mực nước biển (m), độ phân giải 0.1m */
  gpsAlt: number

  /** Số vệ tinh GPS đang kết nối (số nguyên) */
  gpsSats: number

  /** Gia tốc trục X từ IMU (m/s²) */
  accX: number

  /** Gia tốc trục Y từ IMU (m/s²) */
  accY: number

  /** Gia tốc trục Z từ IMU (m/s²) */
  accZ: number

  /** Vận tốc góc trục X từ IMU (°/s) */
  gyoX: number

  /** Vận tốc góc trục Y từ IMU (°/s) */
  gyoY: number

  /** Vận tốc góc trục Z từ IMU (°/s) */
  gyoZ: number

  /** Áp suất không khí (PSI), độ phân giải 0.1 PSI */
  pres: number

  /** Độ ẩm không khí (%RH), độ phân giải 0.1%RH */
  humi: number

  /** Nồng độ khí CO (ppm), độ phân giải 1 ppm */
  co: number

  /** Mật độ hạt bụi PM (μg/m³), độ phân giải 1 μg/m³ */
  pm: number

  /** Timestamp nhận packet tại GCS (Unix ms, do browser tạo) */
  timestamp: number
}

/**
 * Tính phần trăm pin từ điện áp (Li-ion: 3.0V = 0%, 4.2V = 100%).
 * 
 * @param voltage - Điện áp pin (V).
 * @returns Phần trăm pin (0–100), clamped trong khoảng hợp lệ.
 */
export function calculateBatteryPercentage(voltage: number): number {
  const MIN_VOLTAGE = 3.0  // 0%
  const MAX_VOLTAGE = 4.2  // 100%
  
  const percentage = ((voltage - MIN_VOLTAGE) / (MAX_VOLTAGE - MIN_VOLTAGE)) * 100
  
  // Clamp giữa 0–100
  return Math.max(0, Math.min(100, percentage))
}

/**
 * Trạng thái kết nối giữa GCS và ESP32.
 */
export interface ConnectionStatus {
  /** Đang kết nối hay không */
  isConnected: boolean
  /** Thời điểm nhận packet cuối cùng (Unix ms), null nếu chưa nhận packet nào */
  lastPacketTime: number | null
  /** Tổng số packet đã nhận trong phiên hiện tại */
  packetsReceived: number
  /** Loại kết nối đang dùng */
  connectionType: 'websocket' | 'serial' | 'none'
  /** Địa chỉ IP / URL của ESP32 (nếu có) */
  ipAddress?: string
}

/**
 * Parse chuỗi telemetry thô từ ESP32 thành {@link TelemetryPacket}.
 *
 * Hỗ trợ hai định dạng:
 * - **CSV**: 21 trường phân cách bởi dấu phẩy theo thứ tự chuẩn.
 * - **JSON**: chuỗi bắt đầu bằng `{`, phải có `type === "TELEMETRY"`.
 *
 * @param raw - Chuỗi dữ liệu thô nhận từ WebSocket.
 * @returns {@link TelemetryPacket} nếu parse thành công, `null` nếu dữ liệu không hợp lệ.
 *
 * @example
 * // CSV
 * parseTelemetryPacket("14:30:05,150.5,25.30,370,145,330,14:30:04,21.0285,105.8542,150.0,8,0.10,-0.05,9.81,0.50,-0.30,0.20,14.7,55.0,5,12")
 */
export function parseTelemetryPacket(raw: string): TelemetryPacket | null {
  try {
    if (raw.startsWith('{')) {
      // JSON format
      const data = JSON.parse(raw)
      if (data.type === 'TELEMETRY') {
        return {
          time:        data.time       ?? '00:00:00',
          altitude:    data.altitude   ?? 0,
          temp:        data.temp       ?? 0,
          batVoltage:  (data.bat_v     ?? 0) / 100,   // 0.01V → V
          current:     data.current    ?? 0,
          sysVoltage:  (data.sys_v     ?? 0) / 100,   // 0.01V → V
          gpsTime:     data.gps_time   ?? '00:00:00',
          gpsLat:      data.gps_lat    ?? 0,
          gpsLon:      data.gps_lon    ?? 0,
          gpsAlt:      data.gps_alt    ?? 0,
          gpsSats:     data.gps_sats   ?? 0,
          accX:        data.acc_x      ?? 0,
          accY:        data.acc_y      ?? 0,
          accZ:        data.acc_z      ?? 0,
          gyoX:        data.gyo_x      ?? 0,
          gyoY:        data.gyo_y      ?? 0,
          gyoZ:        data.gyo_z      ?? 0,
          pres:        data.pres       ?? 0,
          humi:        data.humi       ?? 0,
          co:          data.co         ?? 0,
          pm:          data.pm         ?? 0,
          timestamp:   Date.now()
        }
      }
      return null
    }

    // CSV format — 21 trường
    // TIME,ALTITUDE,TEMP,BAT_V,CURRENT,SYS_V,GPS_TIME,GPS_LAT,GPS_LON,GPS_ALT,GPS_SATS,
    // ACC_X,ACC_Y,ACC_Z,GYO_X,GYO_Y,GYO_Z,PRES,HUMI,CO,PM
    const p = raw.split(',')
    if (p.length < 21) return null

    return {
      time:       p[0].trim(),
      altitude:   parseFloat(p[1]),
      temp:       parseFloat(p[2]),
      batVoltage: parseFloat(p[3]) / 100,   // 0.01V → V
      current:    parseFloat(p[4]),
      sysVoltage: parseFloat(p[5]) / 100,   // 0.01V → V
      gpsTime:    p[6].trim(),
      gpsLat:     parseFloat(p[7]),
      gpsLon:     parseFloat(p[8]),
      gpsAlt:     parseFloat(p[9]),
      gpsSats:    parseInt(p[10]),
      accX:       parseFloat(p[11]),
      accY:       parseFloat(p[12]),
      accZ:       parseFloat(p[13]),
      gyoX:       parseFloat(p[14]),
      gyoY:       parseFloat(p[15]),
      gyoZ:       parseFloat(p[16]),
      pres:       parseFloat(p[17]),
      humi:       parseFloat(p[18]),
      co:         parseFloat(p[19]),
      pm:         parseFloat(p[20]),
      timestamp:  Date.now()
    }
  } catch (error) {
    console.error('Parse error:', error)
    return null
  }
}

/**
 * Tạo một {@link TelemetryPacket} giả lập để test giao diện mà không cần phần cứng thật.
 *
 * @param timeMs - Thời gian giả lập kể từ khi "khởi động" (ms).
 * @returns Một {@link TelemetryPacket} với dữ liệu ngẫu nhiên hợp lệ.
 */
export function generateMockTelemetry(timeMs: number): TelemetryPacket {
  // Tính giờ UTC giả lập từ timeMs
  const totalSec = Math.floor(timeMs / 1000)
  const hh = String(Math.floor(totalSec / 3600) % 24).padStart(2, '0')
  const mm = String(Math.floor((totalSec % 3600) / 60)).padStart(2, '0')
  const ss = String(totalSec % 60).padStart(2, '0')
  const timeStr = `${hh}:${mm}:${ss}`

  return {
    time:       timeStr,
    altitude:   150 + Math.random() * 20 - 10,                   // 140–160 m
    temp:       22 + Math.random() * 6 - 3,                      // 19–25 °C
    batVoltage: 3.7 + Math.random() * 0.3 - 0.15,               // 3.55–3.85 V
    current:    150 + Math.random() * 50 - 25,                   // 125–175 mA
    sysVoltage: 3.3 + Math.random() * 0.1 - 0.05,               // ~3.3 V
    gpsTime:    timeStr,
    gpsLat:     21.0285 + Math.random() * 0.001 - 0.0005,       // Hanoi area
    gpsLon:     105.8542 + Math.random() * 0.001 - 0.0005,
    gpsAlt:     150 + Math.random() * 10 - 5,                    // 145–155 m
    gpsSats:    Math.floor(6 + Math.random() * 6),               // 6–11
    accX:       Math.random() * 0.4 - 0.2,                       // -0.2 to 0.2 m/s²
    accY:       Math.random() * 0.4 - 0.2,
    accZ:       9.8 + Math.random() * 0.2 - 0.1,                // ~9.8 m/s²
    gyoX:       Math.random() * 4 - 2,                           // -2 to 2 °/s
    gyoY:       Math.random() * 4 - 2,
    gyoZ:       Math.random() * 4 - 2,
    pres:       14.5 + Math.random() * 0.4 - 0.2,               // ~14.7 PSI
    humi:       55 + Math.random() * 20 - 10,                    // 45–65 %RH
    co:         Math.floor(Math.random() * 10),                  // 0–10 ppm
    pm:         Math.floor(Math.random() * 30 + 5),              // 5–35 μg/m³
    timestamp:  Date.now()
  }
}
