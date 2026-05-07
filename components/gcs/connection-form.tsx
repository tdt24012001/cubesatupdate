'use client'

/**
 * @file connection-form.tsx
 * @description Form kết nối WebSocket đến ESP32 và bật/tắt Demo Mode.
 *
 * Cho phép người dùng:
 * 1. Nhập URL WebSocket của ESP32 (mặc định: `ws://192.168.4.1:81`).
 * 2. Nhấn Connect / Disconnect để quản lý kết nối thực.
 * 3. Bật Demo Mode để giả lập dữ liệu telemetry mà không cần phần cứng.
 *
 * Input URL bị disable khi đang kết nối để tránh thay đổi giữa chừng.
 */

import { useState } from 'react'
import { Card, CardContent, CardHeader, CardTitle } from '@/components/ui/card'
import { Button } from '@/components/ui/button'
import { Input } from '@/components/ui/input'
import { Label } from '@/components/ui/label'
import { Wifi, WifiOff, Play, Square } from 'lucide-react'

/** Props của {@link ConnectionForm}. */
interface ConnectionFormProps {
  /** Trạng thái kết nối hiện tại (từ store). */
  isConnected: boolean
  /**
   * Callback khi người dùng nhấn Connect.
   * @param wsUrl - URL WebSocket đã nhập, ví dụ `ws://192.168.4.1:81`.
   */
  onConnect: (wsUrl: string) => void
  /** Callback khi người dùng nhấn Disconnect. */
  onDisconnect: () => void
  /** Callback khi người dùng bật Demo Mode. */
  onStartDemo: () => void
  /** Callback khi người dùng tắt Demo Mode. */
  onStopDemo: () => void
  /** Cờ cho biết Demo Mode đang chạy hay không. */
  isDemoRunning: boolean
}

/**
 * Form kết nối ESP32 qua WebSocket và điều khiển Demo Mode.
 *
 * @param props - Xem {@link ConnectionFormProps}.
 */
export function ConnectionForm({
  isConnected,
  onConnect,
  onDisconnect,
  onStartDemo,
  onStopDemo,
  isDemoRunning
}: ConnectionFormProps) {
  /** URL WebSocket hiện tại trong input field. */
  const [wsUrl, setWsUrl] = useState('ws://192.168.4.1:81')

  /**
   * Toggle kết nối: gọi `onConnect` nếu đang offline, `onDisconnect` nếu đang online.
   */
  const handleConnect = () => {
    if (isConnected) {
      onDisconnect()
    } else {
      onConnect(wsUrl)
    }
  }

  return (
    <Card className="border-border/50 bg-card/80 backdrop-blur">
      <CardHeader className="pb-3">
        <CardTitle className="text-sm font-medium">ESP32 Connection</CardTitle>
      </CardHeader>
      <CardContent className="space-y-4">
        {/* WebSocket URL input */}
        <div className="space-y-2">
          <Label htmlFor="ws-url" className="text-xs text-muted-foreground">
            WebSocket URL
          </Label>
          <Input
            id="ws-url"
            value={wsUrl}
            onChange={(e) => setWsUrl(e.target.value)}
            placeholder="ws://192.168.4.1:81"
            className="font-mono text-sm bg-secondary/50 border-border/50"
            disabled={isConnected}  // Khoá input khi đang kết nối
          />
        </div>

        {/* Connect / Disconnect button */}
        <div className="flex gap-2">
          <Button
            onClick={handleConnect}
            variant={isConnected ? 'destructive' : 'default'}
            className="flex-1"
            size="sm"
          >
            {isConnected ? (
              <>
                <WifiOff className="mr-2 h-4 w-4" />
                Disconnect
              </>
            ) : (
              <>
                <Wifi className="mr-2 h-4 w-4" />
                Connect
              </>
            )}
          </Button>
        </div>

        {/* Demo Mode section */}
        <div className="border-t border-border/50 pt-4">
          <Label className="text-xs text-muted-foreground">Demo Mode</Label>
          <Button
            onClick={isDemoRunning ? onStopDemo : onStartDemo}
            variant="outline"
            className="mt-2 w-full"
            size="sm"
          >
            {isDemoRunning ? (
              <>
                <Square className="mr-2 h-4 w-4" />
                Stop Demo
              </>
            ) : (
              <>
                <Play className="mr-2 h-4 w-4" />
                Start Demo
              </>
            )}
          </Button>
          <p className="mt-2 text-xs text-muted-foreground">
            Simulates ESP32 telemetry data for testing
          </p>
        </div>
      </CardContent>
    </Card>
  )
}
