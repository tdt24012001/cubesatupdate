'use client'

/**
 * @file telemetry-charts.tsx
 * @description Biểu đồ real-time cho các nhóm dữ liệu telemetry + CubeSat 3D orientation.
 *
 * Hiển thị 5 biểu đồ (60 điểm gần nhất = ~1 phút ở 1Hz):
 * 1. CubeSat 3D Orientation (từ ACC + GYO)
 * 2. Altitude (m)
 * 3. Temperature (°C)
 * 4. Environmental: PRES (PSI) + HUMI (%RH)
 * 5. Air Quality: CO (ppm) + PM (μg/m³)
 */

import { TelemetryPacket, calculateBatteryPercentage } from '@/lib/telemetry'
import { Card, CardContent, CardHeader, CardTitle } from '@/components/ui/card'
import {
  LineChart,
  Line,
  XAxis,
  YAxis,
  CartesianGrid,
  Tooltip,
  ResponsiveContainer,
  Legend,
} from 'recharts'
import { CubeSat3D } from './cubesat-3d'

interface TelemetryChartsProps {
  /** Lịch sử packet (mới nhất ở đầu mảng). */
  history: TelemetryPacket[]
  /** Packet hiện tại để cấp dữ liệu cho CubeSat3D. */
  current: TelemetryPacket | null
}

/** Style chung cho Tooltip của Recharts. */
const tooltipStyle = {
  contentStyle: {
    backgroundColor: 'hsl(var(--card))',
    border: '1px solid hsl(var(--border))',
    borderRadius: '6px',
  },
}

/** Style chung cho trục — số màu trắng */
const AXIS_COLOR = '#ffffff'

/**
 * Biểu đồ real-time telemetry và 3D orientation.
 */
export function TelemetryCharts({ history, current }: TelemetryChartsProps) {
  if (history.length === 0) {
    return (
      <Card className="border-border/50 bg-card/50 backdrop-blur">
        <CardHeader>
          <CardTitle className="text-sm font-medium">No chart data</CardTitle>
        </CardHeader>
      </Card>
    )
  }

  // Lấy 60 điểm gần nhất (history mới nhất ở index 0 → reverse để chart đúng chiều)
  const chartData = history
    .slice(0, 60)
    .reverse()
    .map((p, index) => ({
      index,
      time:       p.time,
      altitude:   p.altitude,
      temp:       p.temp,
      batVoltage: p.batVoltage,
      batPercent: calculateBatteryPercentage(p.batVoltage),
      current:    p.current,
      sysVoltage: p.sysVoltage,
      pres:       p.pres,
      humi:       p.humi,
      co:         p.co,
      pm:         p.pm,
    }))

  return (
    <div className="grid gap-6 lg:grid-cols-2">
      {/* ── CubeSat 3D Orientation ── */}
      <CubeSat3D
        accX={current?.accX ?? 0}
        accY={current?.accY ?? 0}
        accZ={current?.accZ ?? 0}
        gyoX={current?.gyoX ?? 0}
        gyoY={current?.gyoY ?? 0}
        gyoZ={current?.gyoZ ?? 0}
      />

      {/* ── Altitude ── */}
      <Card className="border-border/50 bg-card/50 backdrop-blur">
        <CardHeader className="pb-3">
          <CardTitle className="text-sm font-medium">Altitude (m)</CardTitle>
        </CardHeader>
        <CardContent>
          <ResponsiveContainer width="100%" height={200}>
            <LineChart data={chartData}>
              <CartesianGrid strokeDasharray="3 3" stroke="hsl(var(--border))" />
              <XAxis
                dataKey="index"
                stroke={AXIS_COLOR}
                tick={{ fill: AXIS_COLOR, fontSize: 12 }}
              />
              <YAxis
                stroke={AXIS_COLOR}
                tick={{ fill: AXIS_COLOR, fontSize: 12 }}
              />
              <Tooltip {...tooltipStyle} />
              <Line type="monotone" dataKey="altitude" stroke="#38bdf8" strokeWidth={2} dot={false} name="Altitude (m)" />
            </LineChart>
          </ResponsiveContainer>
        </CardContent>
      </Card>

      {/* ── Temperature ── */}
      <Card className="border-border/50 bg-card/50 backdrop-blur">
        <CardHeader className="pb-3">
          <CardTitle className="text-sm font-medium">Temperature (°C)</CardTitle>
        </CardHeader>
        <CardContent>
          <ResponsiveContainer width="100%" height={200}>
            <LineChart data={chartData}>
              <CartesianGrid strokeDasharray="3 3" stroke="hsl(var(--border))" />
              <XAxis
                dataKey="index"
                stroke={AXIS_COLOR}
                tick={{ fill: AXIS_COLOR, fontSize: 12 }}
              />
              <YAxis
                stroke={AXIS_COLOR}
                tick={{ fill: AXIS_COLOR, fontSize: 12 }}
              />
              <Tooltip {...tooltipStyle} />
              <Line type="monotone" dataKey="temp" stroke="#f97316" strokeWidth={2} dot={false} name="Temp (°C)" />
            </LineChart>
          </ResponsiveContainer>
        </CardContent>
      </Card>

      {/* ── Environmental: Pressure + Humidity ── */}
      <Card className="border-border/50 bg-card/50 backdrop-blur">
        <CardHeader className="pb-3">
          <CardTitle className="text-sm font-medium">Environmental</CardTitle>
        </CardHeader>
        <CardContent>
          <ResponsiveContainer width="100%" height={200}>
            <LineChart data={chartData}>
              <CartesianGrid strokeDasharray="3 3" stroke="hsl(var(--border))" />
              <XAxis
                dataKey="index"
                stroke={AXIS_COLOR}
                tick={{ fill: AXIS_COLOR, fontSize: 12 }}
              />
              <YAxis
                yAxisId="left"
                stroke={AXIS_COLOR}
                tick={{ fill: AXIS_COLOR, fontSize: 12 }}
                label={{ value: 'PSI', angle: -90, position: 'insideLeft', fill: AXIS_COLOR }}
              />
              <YAxis
                yAxisId="right"
                orientation="right"
                stroke={AXIS_COLOR}
                tick={{ fill: AXIS_COLOR, fontSize: 12 }}
                label={{ value: '%RH', angle: 90, position: 'insideRight', fill: AXIS_COLOR }}
              />
              <Tooltip {...tooltipStyle} />
              <Legend />
              <Line yAxisId="left"  type="monotone" dataKey="pres" stroke="#a855f7" strokeWidth={2} dot={false} name="Pressure (PSI)" />
              <Line yAxisId="right" type="monotone" dataKey="humi" stroke="#06b6d4" strokeWidth={2} dot={false} name="Humidity (%RH)" />
            </LineChart>
          </ResponsiveContainer>
        </CardContent>
      </Card>

      {/* ── Air Quality: CO + PM ── */}
      <Card className="border-border/50 bg-card/50 backdrop-blur">
        <CardHeader className="pb-3">
          <CardTitle className="text-sm font-medium">Air Quality</CardTitle>
        </CardHeader>
        <CardContent>
          <ResponsiveContainer width="100%" height={200}>
            <LineChart data={chartData}>
              <CartesianGrid strokeDasharray="3 3" stroke="hsl(var(--border))" />
              <XAxis
                dataKey="index"
                stroke={AXIS_COLOR}
                tick={{ fill: AXIS_COLOR, fontSize: 12 }}
              />
              <YAxis
                yAxisId="left"
                stroke={AXIS_COLOR}
                tick={{ fill: AXIS_COLOR, fontSize: 12 }}
                label={{ value: 'ppm', angle: -90, position: 'insideLeft', fill: AXIS_COLOR }}
              />
              <YAxis
                yAxisId="right"
                orientation="right"
                stroke={AXIS_COLOR}
                tick={{ fill: AXIS_COLOR, fontSize: 12 }}
                label={{ value: 'μg/m³', angle: 90, position: 'insideRight', fill: AXIS_COLOR }}
              />
              <Tooltip {...tooltipStyle} />
              <Legend />
              <Line yAxisId="left"  type="monotone" dataKey="co" stroke="#ef4444" strokeWidth={2} dot={false} name="CO (ppm)"    />
              <Line yAxisId="right" type="monotone" dataKey="pm" stroke="#f59e0b" strokeWidth={2} dot={false} name="PM (μg/m³)" />
            </LineChart>
          </ResponsiveContainer>
        </CardContent>
      </Card>
    </div>
  )
}
