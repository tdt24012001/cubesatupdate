'use client'

import { useState } from 'react'
import { Card, CardContent, CardHeader, CardTitle } from '@/components/ui/card'
import { Button } from '@/components/ui/button'
import { Slider } from '@/components/ui/slider'
import { Badge } from '@/components/ui/badge'
import { Cpu, Send } from 'lucide-react'

interface ServoControlProps {
  isConnected: boolean
  onSendCommand: (command: string) => void
}

export function ServoControl({ isConnected, onSendCommand }: ServoControlProps) {
  const [angle, setAngle] = useState(90)
  const [isSending, setIsSending] = useState(false)
  const [lastSent, setLastSent] = useState<number | null>(null)

  const sendServo = (deg: number) => {
    if (!isConnected) return
    setIsSending(true)
    onSendCommand(`CMD:SERVO:${deg}`)
    setLastSent(deg)
    setTimeout(() => setIsSending(false), 500)
  }

  return (
    <Card className="border-border/50 bg-card/80 backdrop-blur">
      <CardHeader className="pb-3">
        <div className="flex items-center justify-between">
          <CardTitle className="text-sm font-medium flex items-center gap-2">
            <Cpu className="h-4 w-4 text-primary" />
            Servo SG90 (STM32 PB1)
          </CardTitle>
          <Badge variant={isConnected ? 'default' : 'secondary'}>
            {isConnected ? 'READY' : 'OFFLINE'}
          </Badge>
        </div>
      </CardHeader>

      <CardContent className="space-y-4">
        {/* Angle display */}
        <div className="flex flex-col items-center gap-1 py-2">
          <span className="text-4xl font-bold font-mono text-primary">{angle}°</span>
          {lastSent !== null && (
            <span className="text-xs text-muted-foreground">Đã gửi: {lastSent}°</span>
          )}
        </div>

        {/* Slider 0-180 */}
        <div className="space-y-1">
          <div className="flex justify-between text-xs text-muted-foreground">
            <span>0°</span>
            <span>Góc Servo SG90</span>
            <span>180°</span>
          </div>
          <Slider
            value={[angle]}
            onValueChange={(v) => setAngle(v[0])}
            min={0}
            max={180}
            step={1}
            disabled={!isConnected}
            className="w-full"
          />
        </div>

        {/* Quick presets */}
        <div className="grid grid-cols-3 gap-2">
          <Button variant="outline" size="sm" onClick={() => { setAngle(0); sendServo(0) }} disabled={!isConnected}>
            0°
          </Button>
          <Button variant="outline" size="sm" onClick={() => { setAngle(90); sendServo(90) }} disabled={!isConnected}>
            90°
          </Button>
          <Button variant="outline" size="sm" onClick={() => { setAngle(180); sendServo(180) }} disabled={!isConnected}>
            180°
          </Button>
        </div>

        {/* Send */}
        <Button onClick={() => sendServo(angle)} size="sm" disabled={!isConnected} className="w-full">
          <Send className={`mr-2 h-4 w-4 ${isSending ? 'animate-pulse' : ''}`} />
          {isSending ? 'Đang gửi...' : 'Gửi lệnh'}
        </Button>

        {!isConnected && (
          <p className="text-xs text-destructive text-center">Kết nối ESP32 để điều khiển servo</p>
        )}

        <div className="border-t border-border/50 pt-2 text-xs text-muted-foreground">
          <p>GCS → ESP32 → UART → STM32 PB1 → SG90</p>
          <p className="font-mono">CMD:SERVO:&lt;angle&gt;</p>
        </div>
      </CardContent>
    </Card>
  )
}
