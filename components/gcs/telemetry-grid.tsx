'use client'

/**
 * @file telemetry-grid.tsx
 * @description Grid hiển thị tất cả các metric telemetry dưới dạng card.
 *
 * Hiển thị 18 metric từ payload:
 * TIME, ALTITUDE, TEMP, BAT_V, CURRENT, SYS_V,
 * GPS_TIME, GPS_LAT, GPS_LON, GPS_ALT, GPS_SATS,
 * PRES, HUMI, CO, PM
 */

import { TelemetryPacket, calculateBatteryPercentage } from '@/lib/telemetry'
import { Card, CardContent } from '@/components/ui/card'
import {
  Thermometer,
  Gauge,
  Zap,
  MapPin,
  Satellite,
  Wind,
  Droplets,
  Activity,
  Clock,
  Battery,
  ArrowUp,
  Cpu,
  CloudFog,
} from 'lucide-react'

interface TelemetryGridProps {
  /** Packet telemetry mới nhất, null nếu chưa có dữ liệu. */
  data: TelemetryPacket | null
}

/**
 * Grid các card metric telemetry.
 * Hiển thị placeholder khi chưa có dữ liệu.
 */
export function TelemetryGrid({ data }: TelemetryGridProps) {
  if (!data) {
    return (
      <div className="grid gap-4 md:grid-cols-2 lg:grid-cols-4">
        <Card className="border-border/50 bg-card/50">
          <CardContent className="p-4">
            <p className="text-sm text-muted-foreground">No telemetry data</p>
          </CardContent>
        </Card>
      </div>
    )
  }

  const batteryPercent = calculateBatteryPercentage(data.batVoltage)

  const metrics = [
    {
      label: 'TIME (UTC)',
      value: data.time,
      icon: Clock,
      color: 'text-blue-400',
    },
    {
      label: 'ALTITUDE',
      value: `${data.altitude.toFixed(1)} m`,
      icon: ArrowUp,
      color: 'text-sky-400',
    },
    {
      label: 'TEMPERATURE',
      value: `${data.temp.toFixed(2)} °C`,
      icon: Thermometer,
      color: 'text-orange-400',
    },
    {
      label: 'BAT VOLTAGE',
      value: `${data.batVoltage.toFixed(2)} V`,
      icon: Battery,
      color: 'text-yellow-400',
    },
    {
      label: 'BAT PERCENTAGE',
      value: `${batteryPercent.toFixed(0)} %`,
      icon: Battery,
      color: batteryPercent > 50 ? 'text-green-400' : batteryPercent > 20 ? 'text-yellow-400' : 'text-red-400',
      showProgress: true,
      progress: batteryPercent,
    },
    {
      label: 'CURRENT',
      value: `${data.current.toFixed(1)} mA`,
      icon: Zap,
      color: 'text-green-400',
    },
    {
      label: 'SYS VOLTAGE',
      value: `${data.sysVoltage.toFixed(2)} V`,
      icon: Cpu,
      color: 'text-lime-400',
    },
    {
      label: 'GPS TIME (UTC)',
      value: data.gpsTime,
      icon: Clock,
      color: 'text-indigo-400',
    },
    {
      label: 'GPS LATITUDE',
      value: `${data.gpsLat.toFixed(4)}° N`,
      icon: MapPin,
      color: 'text-emerald-400',
    },
    {
      label: 'GPS LONGITUDE',
      value: `${data.gpsLon.toFixed(4)}° W`,
      icon: MapPin,
      color: 'text-teal-400',
    },
    {
      label: 'GPS ALTITUDE',
      value: `${data.gpsAlt.toFixed(1)} m`,
      icon: Activity,
      color: 'text-cyan-400',
    },
    {
      label: 'GPS SATELLITES',
      value: `${data.gpsSats}`,
      icon: Satellite,
      color: 'text-green-500',
    },
    {
      label: 'PRESSURE',
      value: `${data.pres.toFixed(1)} PSI`,
      icon: Gauge,
      color: 'text-purple-400',
    },
    {
      label: 'HUMIDITY',
      value: `${data.humi.toFixed(1)} %RH`,
      icon: Droplets,
      color: 'text-cyan-500',
    },
    {
      label: 'CO',
      value: `${data.co.toFixed(0)} ppm`,
      icon: Wind,
      color: 'text-red-400',
    },
    {
      label: 'PM (DUST)',
      value: `${data.pm.toFixed(0)} μg/m³`,
      icon: CloudFog,
      color: 'text-amber-400',
    },
  ]

  return (
    <div className="grid gap-4 md:grid-cols-2 lg:grid-cols-4">
      {metrics.map((metric) => {
        const Icon = metric.icon
        return (
          <Card key={metric.label} className="border-border/50 bg-card/50 backdrop-blur">
            <CardContent className="p-4">
              <div className="flex items-center justify-between">
                <div className="space-y-1 flex-1">
                  <p className="text-xs text-muted-foreground">{metric.label}</p>
                  <p className="text-lg font-bold font-mono">{metric.value}</p>
                  
                  {/* Progress bar cho pin % */}
                  {metric.showProgress && (
                    <div className="mt-2 w-full bg-secondary/50 rounded-full h-2 overflow-hidden">
                      <div
                        className={`h-full transition-all duration-300 ${
                          metric.progress! > 50
                            ? 'bg-green-500'
                            : metric.progress! > 20
                            ? 'bg-yellow-500'
                            : 'bg-red-500'
                        }`}
                        style={{ width: `${metric.progress}%` }}
                      />
                    </div>
                  )}
                </div>
                <Icon className={`h-8 w-8 ${metric.color} opacity-80 ml-2`} />
              </div>
            </CardContent>
          </Card>
        )
      })}
    </div>
  )
}
