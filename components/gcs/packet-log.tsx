'use client'

/**
 * @file packet-log.tsx
 * @description Terminal log hiển thị 20 packet gần nhất theo định dạng compact.
 *
 * Mỗi dòng log hiển thị:
 *   [TIME] ALT:<m> T:<°C> BAT:<V> I:<mA> CO:<ppm> PM:<μg/m³> SAT:<n>
 */

import { TelemetryPacket } from '@/lib/telemetry'
import { Card, CardContent, CardHeader, CardTitle } from '@/components/ui/card'
import { ScrollArea } from '@/components/ui/scroll-area'
import { Terminal } from 'lucide-react'

interface PacketLogProps {
  /** Lịch sử packet (mới nhất ở đầu mảng). */
  history: TelemetryPacket[]
}

/**
 * Scrollable terminal log hiển thị 20 packet gần nhất.
 */
export function PacketLog({ history }: PacketLogProps) {
  return (
    <Card className="border-border/50 bg-card/80 backdrop-blur">
      <CardHeader className="pb-2">
        <CardTitle className="flex items-center gap-2 text-sm font-medium">
          <Terminal className="h-4 w-4 text-primary" />
          Packet Log
        </CardTitle>
      </CardHeader>
      <CardContent>
        <ScrollArea className="h-[200px] rounded-md bg-secondary/30 p-2">
          <div className="space-y-1 font-mono text-xs">
            {history.length === 0 ? (
              <div className="text-muted-foreground">Waiting for packets...</div>
            ) : (
              history.slice(0, 20).map((packet, index) => (
                <div key={index} className="flex flex-wrap gap-2 text-muted-foreground">
                  {/* Timestamp UTC từ payload */}
                  <span className="text-primary">[{packet.time}]</span>
                  <span>ALT:{packet.altitude.toFixed(0)}m</span>
                  <span>T:{packet.temp.toFixed(1)}°C</span>
                  <span>BAT:{packet.batVoltage.toFixed(2)}V</span>
                  <span>I:{packet.current.toFixed(0)}mA</span>
                  <span>PRES:{packet.pres.toFixed(1)}PSI</span>
                  <span>HUMI:{packet.humi.toFixed(0)}%</span>
                  <span>CO:{packet.co.toFixed(0)}ppm</span>
                  <span>PM:{packet.pm.toFixed(0)}μg</span>
                  <span className="text-accent">SAT:{packet.gpsSats}</span>
                </div>
              ))
            )}
          </div>
        </ScrollArea>
      </CardContent>
    </Card>
  )
}
