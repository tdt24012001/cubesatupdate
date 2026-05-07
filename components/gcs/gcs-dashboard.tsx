'use client'

/**
 * @file gcs-dashboard.tsx
 * @description Component gốc của Ground Control Station (GCS).
 *
 * Đây là component duy nhất sở hữu toàn bộ state của ứng dụng:
 * - Quản lý vòng đời WebSocket (kết nối / ngắt kết nối / xử lý lỗi).
 * - Chạy Demo Mode bằng `setInterval` để giả lập dữ liệu từ ESP32.
 * - Phân phối dữ liệu xuống các component con qua props.
 *
 * Layout:
 * ```
 * Header (logo + trạng thái ONLINE/OFFLINE)
 * ├── Sidebar (280px)
 * │   ├── ConnectionForm  — nhập URL WebSocket, bật/tắt Demo
 * │   ├── StatusPanel     — thống kê kết nối
 * │   ├── ServoControl    — điều khiển servo SG90
 * │   └── IMUPanel        — dữ liệu gia tốc / con quay hồi chuyển
 * └── Main content
 *     ├── System info bar (uptime, packet count)
 *     ├── TelemetryGrid   — 11 metric cards
 *     ├── TelemetryCharts — biểu đồ real-time + 3D orientation
 *     └── PacketLog       — terminal log 20 packet gần nhất
 * Footer
 * ```
 */

import { useState, useCallback, useRef, useEffect } from 'react'
import {
  TelemetryPacket,
  parseTelemetryPacket,
  generateMockTelemetry
} from '@/lib/telemetry'
import {
  TelemetryStore,
  initialStore,
  addPacket,
  setConnected
} from '@/lib/telemetry-store'
import { StatusPanel } from './status-panel'
import { TelemetryGrid } from './telemetry-grid'
import { IMUPanel } from './imu-panel'
import { TelemetryCharts } from './telemetry-charts'
import { PacketLog } from './packet-log'
import { ConnectionForm } from './connection-form'
import { ServoControl } from './servo-control'
import { Satellite } from 'lucide-react'

/**
 * Root component của ứng dụng GCS.
 *
 * Không nhận props — tự quản lý toàn bộ state nội bộ.
 */
export function GCSDashboard() {
  /** Toàn bộ state telemetry: current packet, history, connection status. */
  const [store, setStore] = useState<TelemetryStore>(initialStore)

  /** Cờ cho biết Demo Mode đang chạy hay không. */
  const [isDemoRunning, setIsDemoRunning] = useState(false)

  /** Tham chiếu đến WebSocket hiện tại (null nếu chưa kết nối). */
  const wsRef = useRef<WebSocket | null>(null)

  /** Tham chiếu đến interval của Demo Mode. */
  const demoIntervalRef = useRef<NodeJS.Timeout | null>(null)

  /** Bộ đếm thời gian giả lập cho Demo Mode (ms). */
  const timeRef = useRef(0)

  /** URL WebSocket hiện tại để dùng cho auto-reconnect. */
  const wsUrlRef = useRef<string>('')

  /** Timeout cho auto-reconnect. */
  const reconnectTimeoutRef = useRef<NodeJS.Timeout | null>(null)

  /** Cờ cho biết người dùng có chủ động disconnect hay không. */
  const manualDisconnectRef = useRef(false)

  /**
   * Ticker 1 giây để force re-render, cập nhật "time since last packet"
   * trong StatusPanel mà không cần packet mới.
   */
  const [, setTick] = useState(0)
  useEffect(() => {
    const interval = setInterval(() => setTick(t => t + 1), 1000)
    return () => clearInterval(interval)
  }, [])

  /**
   * Xử lý một packet telemetry mới: thêm vào store qua `addPacket`.
   * Dùng `useCallback` để tránh tạo lại hàm mỗi render.
   */
  const handlePacket = useCallback((packet: TelemetryPacket) => {
    setStore(prev => addPacket(prev, packet))
  }, [])

  /**
   * Kết nối đến ESP32 qua WebSocket.
   * - `onopen`: đánh dấu connected, bật ping heartbeat mỗi 10 giây.
   * - `onmessage`: parse packet và gọi `handlePacket`.
   * - `onclose` / `onerror`: đánh dấu disconnected, tự động reconnect sau 3 giây
   *   (trừ khi người dùng chủ động disconnect).
   *
   * @param wsUrl - URL WebSocket của ESP32, ví dụ `ws://192.168.4.1:81`.
   */
  const handleConnect = useCallback((wsUrl: string) => {
    // Lưu URL để dùng cho auto-reconnect
    wsUrlRef.current = wsUrl
    manualDisconnectRef.current = false

    // Xoá reconnect timeout cũ nếu có
    if (reconnectTimeoutRef.current) {
      clearTimeout(reconnectTimeoutRef.current)
      reconnectTimeoutRef.current = null
    }

    try {
      const ws = new WebSocket(wsUrl)

      ws.onopen = () => {
        setStore(prev => setConnected(prev, true, 'websocket', wsUrl))
      }

      ws.onmessage = (event) => {
        const packet = parseTelemetryPacket(event.data)
        if (packet) {
          handlePacket(packet)
        }
      }

      ws.onclose = () => {
        setStore(prev => setConnected(prev, false, 'none'))
        wsRef.current = null

        // Auto-reconnect sau 3 giây nếu không phải do người dùng disconnect
        if (!manualDisconnectRef.current) {
          reconnectTimeoutRef.current = setTimeout(() => {
            if (!manualDisconnectRef.current && wsUrlRef.current) {
              handleConnect(wsUrlRef.current)
            }
          }, 3000)
        }
      }

      ws.onerror = () => {
        setStore(prev => setConnected(prev, false, 'none'))
        wsRef.current = null
      }

      wsRef.current = ws
    } catch {
      setStore(prev => setConnected(prev, false, 'none'))

      // Thử lại sau 3 giây nếu không phải do người dùng disconnect
      if (!manualDisconnectRef.current) {
        reconnectTimeoutRef.current = setTimeout(() => {
          if (!manualDisconnectRef.current && wsUrlRef.current) {
            handleConnect(wsUrlRef.current)
          }
        }, 3000)
      }
    }
  }, [handlePacket])

  /**
   * Ngắt kết nối WebSocket — đánh dấu manual disconnect để tắt auto-reconnect.
   */
  const handleDisconnect = useCallback(() => {
    manualDisconnectRef.current = true

    // Huỷ reconnect timeout nếu đang chờ
    if (reconnectTimeoutRef.current) {
      clearTimeout(reconnectTimeoutRef.current)
      reconnectTimeoutRef.current = null
    }

    if (wsRef.current) {
      wsRef.current.close()
      wsRef.current = null
    }
    setStore(prev => setConnected(prev, false, 'none'))
  }, [])

  /**
   * Bắt đầu Demo Mode: tạo packet giả lập mỗi 1 giây bằng `setInterval`.
   * Đặt connection type thành `'websocket'` với IP là `'DEMO MODE'`.
   */
  const handleStartDemo = useCallback(() => {
    setIsDemoRunning(true)
    setStore(prev => setConnected(prev, true, 'websocket', 'DEMO MODE'))

    demoIntervalRef.current = setInterval(() => {
      timeRef.current += 1000
      const mockPacket = generateMockTelemetry(timeRef.current)
      handlePacket(mockPacket)
    }, 1000)
  }, [handlePacket])

  /**
   * Dừng Demo Mode: xoá interval, reset bộ đếm thời gian, đặt store về offline.
   */
  const handleStopDemo = useCallback(() => {
    setIsDemoRunning(false)
    if (demoIntervalRef.current) {
      clearInterval(demoIntervalRef.current)
      demoIntervalRef.current = null
    }
    timeRef.current = 0
    setStore(prev => setConnected(prev, false, 'none'))
  }, [])

  /**
   * Gửi lệnh điều khiển đến ESP32 qua WebSocket (nếu đang kết nối).
   * Hiện tại dùng để gửi lệnh servo: `CMD:SERVO:<angle>`.
   *
   * @param command - Chuỗi lệnh cần gửi, ví dụ `"CMD:SERVO:90"`.
   */
  const handleSendCommand = useCallback((command: string) => {
    if (wsRef.current && wsRef.current.readyState === WebSocket.OPEN) {
      wsRef.current.send(command)
    }
  }, [])

  /** Cleanup khi component unmount: đóng WebSocket, xoá interval và timeout. */
  useEffect(() => {
    return () => {
      manualDisconnectRef.current = true
      if (wsRef.current) wsRef.current.close()
      if (demoIntervalRef.current) clearInterval(demoIntervalRef.current)
      if (reconnectTimeoutRef.current) clearTimeout(reconnectTimeoutRef.current)
    }
  }, [])

  return (
    <div className="min-h-screen bg-background">
      {/* ── Header ── */}
      <header className="border-b border-border/50 bg-card/50 backdrop-blur sticky top-0 z-10">
        <div className="mx-auto max-w-7xl px-4 py-4">
          <div className="flex items-center justify-between">
            <div className="flex items-center gap-3">
              <div className="flex h-10 w-10 items-center justify-center rounded-lg bg-primary/10">
                <Satellite className="h-6 w-6 text-primary" />
              </div>
              <div>
                <h1 className="text-xl font-bold text-foreground">CubeSat GCS</h1>
                <p className="text-xs text-muted-foreground">Ground Control Station</p>
              </div>
            </div>
            {/* Chỉ báo ONLINE / OFFLINE */}
            <div className="flex items-center gap-2">
              <div className={`h-2 w-2 rounded-full ${store.connection.isConnected ? 'bg-accent animate-pulse' : 'bg-destructive'}`} />
              <span className="text-sm text-muted-foreground">
                {store.connection.isConnected ? 'ONLINE' : 'OFFLINE'}
              </span>
            </div>
          </div>
        </div>
      </header>

      {/* ── Main Content ── */}
      <main className="mx-auto max-w-7xl px-4 py-6">
        <div className="grid gap-6 lg:grid-cols-[280px_1fr]">

          {/* ── Sidebar ── */}
          <div className="space-y-4">
            <ConnectionForm
              isConnected={store.connection.isConnected}
              onConnect={handleConnect}
              onDisconnect={handleDisconnect}
              onStartDemo={handleStartDemo}
              onStopDemo={handleStopDemo}
              isDemoRunning={isDemoRunning}
            />
            <StatusPanel connection={store.connection} />
            <ServoControl
              isConnected={store.connection.isConnected}
              onSendCommand={handleSendCommand}
            />
            <IMUPanel data={store.current} />
          </div>

          {/* ── Main Dashboard ── */}
          <div className="space-y-6">
            {/* System info bar: TIME + packet count */}
            {store.current && (
              <div className="flex items-center gap-4 rounded-lg bg-secondary/30 px-4 py-2">
                <div className="flex items-center gap-2">
                  <span className="text-xs text-muted-foreground">TIME (UTC):</span>
                  <span className="font-mono text-sm font-bold text-primary">
                    {store.current.time}
                  </span>
                </div>
                <div className="flex items-center gap-2">
                  <span className="text-xs text-muted-foreground">PACKETS:</span>
                  <span className="font-mono text-sm font-bold text-foreground">
                    {store.connection.packetsReceived}
                  </span>
                </div>
              </div>
            )}

            {/* Telemetry Values */}
            <section>
              <h2 className="mb-3 text-sm font-medium text-muted-foreground uppercase tracking-wider">
                Telemetry Data
              </h2>
              <TelemetryGrid data={store.current} />
            </section>

            {/* Real-time Charts + 3D Orientation */}
            <section>
              <h2 className="mb-3 text-sm font-medium text-muted-foreground uppercase tracking-wider">
                Real-time Charts
              </h2>
              <TelemetryCharts history={store.history} current={store.current} />
            </section>

            {/* Packet Log */}
            <section>
              <PacketLog history={store.history} />
            </section>
          </div>
        </div>
      </main>

      {/* ── Footer ── */}
      <footer className="border-t border-border/50 bg-card/30">
        <div className="mx-auto max-w-7xl px-4 py-4">
          <p className="text-center text-xs text-muted-foreground">
            CubeSat Ground Control Station - STM32 + NRF24L01 + ESP32 Telemetry System
          </p>
        </div>
      </footer>
    </div>
  )
}
