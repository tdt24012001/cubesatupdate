/**
 * @file telemetry-store.ts
 * @description Pure functional state store cho dữ liệu telemetry CubeSat.
 *
 * Không dùng Redux hay Zustand — toàn bộ state được quản lý bằng
 * React `useState` + các pure function reducer trong file này.
 *
 * Cấu trúc state:
 * ```
 * TelemetryStore
 *   ├── current   — packet mới nhất (hoặc null nếu chưa có)
 *   ├── history   — ring buffer tối đa MAX_HISTORY packet (mới nhất ở đầu)
 *   └── connection — trạng thái kết nối WebSocket
 * ```
 */

import { TelemetryPacket, ConnectionStatus } from './telemetry'

/** Số packet tối đa lưu trong history (ring buffer). */
const MAX_HISTORY = 100

/**
 * Toàn bộ state của ứng dụng GCS.
 */
export interface TelemetryStore {
  /** Packet telemetry mới nhất nhận được, `null` nếu chưa có dữ liệu. */
  current: TelemetryPacket | null
  /**
   * Lịch sử các packet, sắp xếp mới nhất ở đầu mảng.
   * Tối đa {@link MAX_HISTORY} phần tử.
   */
  history: TelemetryPacket[]
  /** Trạng thái kết nối hiện tại với ESP32. */
  connection: ConnectionStatus
}

/**
 * Giá trị khởi tạo của store — dùng khi component mount lần đầu.
 * Chưa có dữ liệu, chưa kết nối.
 */
export const initialStore: TelemetryStore = {
  current: null,
  history: [],
  connection: {
    isConnected: false,
    lastPacketTime: null,
    packetsReceived: 0,
    connectionType: 'none'
  }
}

/**
 * Thêm một packet mới vào store (pure function — không mutate state cũ).
 *
 * - Đặt `current` = packet mới.
 * - Prepend packet vào `history`, cắt bớt nếu vượt quá {@link MAX_HISTORY}.
 * - Cập nhật `lastPacketTime` và tăng `packetsReceived`.
 *
 * @param store - Store hiện tại.
 * @param packet - Packet mới vừa nhận được.
 * @returns Store mới với packet đã được thêm vào.
 */
export function addPacket(store: TelemetryStore, packet: TelemetryPacket): TelemetryStore {
  // Prepend rồi cắt để giữ ring buffer <= MAX_HISTORY
  const history = [packet, ...store.history].slice(0, MAX_HISTORY)

  return {
    current: packet,
    history,
    connection: {
      ...store.connection,
      lastPacketTime: packet.timestamp,
      packetsReceived: store.connection.packetsReceived + 1
    }
  }
}

/**
 * Cập nhật trạng thái kết nối trong store (pure function).
 *
 * @param store - Store hiện tại.
 * @param connected - `true` nếu đang kết nối, `false` nếu ngắt kết nối.
 * @param type - Loại kết nối (`'websocket'`, `'serial'`, hoặc `'none'`).
 *               Tự động đặt thành `'none'` khi `connected = false`.
 * @param ip - Địa chỉ IP hoặc URL của ESP32 (tuỳ chọn, chỉ dùng khi kết nối).
 * @returns Store mới với trạng thái kết nối đã cập nhật.
 */
export function setConnected(
  store: TelemetryStore,
  connected: boolean,
  type: ConnectionStatus['connectionType'] = 'websocket',
  ip?: string
): TelemetryStore {
  return {
    ...store,
    connection: {
      ...store.connection,
      isConnected: connected,
      connectionType: connected ? type : 'none',
      ipAddress: ip
    }
  }
}
