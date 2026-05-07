'use client'

/**
 * @file status-panel.tsx
 * @description Panel hiển thị trạng thái kết nối giữa GCS và ESP32.
 *
 * Hiển thị các thông tin:
 * - Trạng thái kết nối (Connected / Disconnected) với icon tương ứng.
 * - Loại kết nối (websocket / serial / none).
 * - Địa chỉ IP / URL của ESP32 (nếu có).
 * - Tổng số packet đã nhận.
 * - Thời gian kể từ packet cuối cùng (cập nhật mỗi giây nhờ ticker trong GCSDashboard).
 */

import { ConnectionStatus } from '@/lib/telemetry'
import { Card, CardContent, CardHeader, CardTitle } from '@/components/ui/card'
import { Wifi, WifiOff, Radio, Clock } from 'lucide-react'

/** Props của {@link StatusPanel}. */
interface StatusPanelProps {
  /** Trạng thái kết nối hiện tại từ {@link TelemetryStore}. */
  connection: ConnectionStatus
}

/**
 * Panel thống kê trạng thái kết nối WebSocket với ESP32.
 *
 * @param props - Xem {@link StatusPanelProps}.
 */
export function StatusPanel({ connection }: StatusPanelProps) {
  /**
   * Tính số giây kể từ packet cuối cùng.
   * Trả về `null` nếu chưa nhận packet nào.
   */
  const timeSinceLastPacket = connection.lastPacketTime
    ? Math.floor((Date.now() - connection.lastPacketTime) / 1000)
    : null

  return (
    <Card className="border-border/50 bg-card/80 backdrop-blur">
      <CardHeader className="pb-3">
        <CardTitle className="flex items-center gap-2 text-sm font-medium">
          <Radio className="h-4 w-4 text-primary" />
          Connection Status
        </CardTitle>
      </CardHeader>
      <CardContent className="space-y-3">
        {/* Connected / Disconnected */}
        <div className="flex items-center justify-between">
          <span className="text-muted-foreground text-sm">Status</span>
          <div className="flex items-center gap-2">
            {connection.isConnected ? (
              <>
                <Wifi className="h-4 w-4 text-accent" />
                <span className="text-accent text-sm font-medium">Connected</span>
              </>
            ) : (
              <>
                <WifiOff className="h-4 w-4 text-destructive" />
                <span className="text-destructive text-sm font-medium">Disconnected</span>
              </>
            )}
          </div>
        </div>

        {/* Connection type: websocket / serial / none */}
        <div className="flex items-center justify-between">
          <span className="text-muted-foreground text-sm">Type</span>
          <span className="text-foreground text-sm font-mono uppercase">
            {connection.connectionType}
          </span>
        </div>

        {/* IP Address (chỉ hiện khi có) */}
        {connection.ipAddress && (
          <div className="flex items-center justify-between">
            <span className="text-muted-foreground text-sm">IP Address</span>
            <span className="text-foreground text-sm font-mono">
              {connection.ipAddress}
            </span>
          </div>
        )}

        {/* Tổng số packet đã nhận */}
        <div className="flex items-center justify-between">
          <span className="text-muted-foreground text-sm">Packets</span>
          <span className="text-foreground text-sm font-mono">
            {connection.packetsReceived.toLocaleString()}
          </span>
        </div>

        {/* Thời gian kể từ packet cuối */}
        <div className="flex items-center justify-between">
          <span className="text-muted-foreground text-sm">Last Packet</span>
          <div className="flex items-center gap-1 text-sm">
            <Clock className="h-3 w-3 text-muted-foreground" />
            <span className="font-mono text-foreground">
              {timeSinceLastPacket !== null ? `${timeSinceLastPacket}s ago` : '--'}
            </span>
          </div>
        </div>
      </CardContent>
    </Card>
  )
}
