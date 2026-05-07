'use client'

/**
 * @file imu-panel.tsx
 * @description Panel hiển thị dữ liệu IMU (gia tốc + con quay hồi chuyển) từ CubeSat.
 *
 * Hiển thị 6 trục:
 * - ACC_X, ACC_Y, ACC_Z (m/s²)
 * - GYO_X, GYO_Y, GYO_Z (°/s)
 */

import { TelemetryPacket } from '@/lib/telemetry'
import { Card, CardContent, CardHeader, CardTitle } from '@/components/ui/card'
import { Activity } from 'lucide-react'

interface IMUPanelProps {
  /** Packet telemetry mới nhất, null nếu chưa có dữ liệu. */
  data: TelemetryPacket | null
}

/**
 * Panel IMU hiển thị gia tốc và vận tốc góc 3 trục.
 */
export function IMUPanel({ data }: IMUPanelProps) {
  if (!data) {
    return (
      <Card className="border-border/50 bg-card/80 backdrop-blur">
        <CardHeader className="pb-3">
          <CardTitle className="text-sm font-medium flex items-center gap-2">
            <Activity className="h-4 w-4" />
            IMU Data
          </CardTitle>
        </CardHeader>
        <CardContent>
          <p className="text-xs text-muted-foreground">No IMU data</p>
        </CardContent>
      </Card>
    )
  }

  const imuData = [
    { label: 'ACC X', value: data.accX.toFixed(3), unit: 'm/s²', color: 'text-red-400' },
    { label: 'ACC Y', value: data.accY.toFixed(3), unit: 'm/s²', color: 'text-green-400' },
    { label: 'ACC Z', value: data.accZ.toFixed(3), unit: 'm/s²', color: 'text-blue-400' },
    { label: 'GYO X', value: data.gyoX.toFixed(3), unit: '°/s',  color: 'text-orange-400' },
    { label: 'GYO Y', value: data.gyoY.toFixed(3), unit: '°/s',  color: 'text-purple-400' },
    { label: 'GYO Z', value: data.gyoZ.toFixed(3), unit: '°/s',  color: 'text-cyan-400' },
  ]

  return (
    <Card className="border-border/50 bg-card/80 backdrop-blur">
      <CardHeader className="pb-3">
        <CardTitle className="text-sm font-medium flex items-center gap-2">
          <Activity className="h-4 w-4" />
          IMU Data
        </CardTitle>
      </CardHeader>
      <CardContent className="space-y-3">
        {imuData.map((item) => (
          <div key={item.label} className="flex items-center justify-between">
            <span className="text-xs text-muted-foreground">{item.label}</span>
            <span className={`font-mono text-sm font-medium ${item.color}`}>
              {item.value}{' '}
              <span className="text-xs text-muted-foreground">{item.unit}</span>
            </span>
          </div>
        ))}
      </CardContent>
    </Card>
  )
}
