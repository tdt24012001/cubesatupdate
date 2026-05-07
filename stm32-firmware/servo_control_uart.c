/*
 * =====================================================
 * STM32 SERVO CONTROL VIA UART
 * =====================================================
 * 
 * Chức năng:
 * - Nhận lệnh từ ESP32 qua UART (format: CMD:SERVO:<angle>\n)
 * - Điều khiển servo SG90 ở chân PB1 bằng PWM (TIM3_CH4)
 * - Góc servo: 0-180 độ
 * - PWM: 50Hz (20ms period), pulse width 1-2ms
 *   0°   → 1ms  (5% duty)
 *   90°  → 1.5ms (7.5% duty)
 *   180° → 2ms  (10% duty)
 * 
 * Hardware:
 * - STM32F103C8T6 (Blue Pill)
 * - Servo SG90 kết nối:
 *     PB1 (TIM3_CH4) → Signal (vàng/cam)
 *     5V → VCC (đỏ)
 *     GND → GND (nâu/đen)
 * - UART từ ESP32:
 *     PA10 (USART1_RX) ← ESP32 TX2 (GPIO17)
 *     PA9  (USART1_TX) → ESP32 RX2 (GPIO16) [optional]
 *     GND chung
 * 
 * Cấu hình:
 * - USART1: 115200 baud, 8N1
 * - TIM3_CH4 (PB1): PWM 50Hz
 * - System Clock: 72MHz (HSE 8MHz → PLL)
 */

#include "stm32f10x.h"
#include <string.h>
#include <stdlib.h>

// ========== DEFINES ==========
#define UART_BAUD 115200
#define SERVO_MIN_PULSE 1000  // 1ms = 0°
#define SERVO_MAX_PULSE 2000  // 2ms = 180°
#define SERVO_PERIOD 20000    // 20ms = 50Hz

// ========== GLOBALS ==========
volatile char uartRxBuffer[64];
volatile uint8_t uartRxIndex = 0;
volatile uint8_t uartCmdReady = 0;

// ========== FUNCTION PROTOTYPES ==========
void SystemClock_Config(void);
void GPIO_Config(void);
void USART1_Config(void);
void TIM3_PWM_Config(void);
void Servo_SetAngle(uint16_t angle);
void ProcessCommand(char* cmd);

// ========== MAIN ==========
int main(void) {
    SystemClock_Config();
    GPIO_Config();
    USART1_Config();
    TIM3_PWM_Config();
    
    // Khởi tạo servo ở 90°
    Servo_SetAngle(90);
    
    // Gửi thông báo ready
    char* msg = "STM32 Servo Ready\r\n";
    for (int i = 0; msg[i] != '\0'; i++) {
        while (!(USART1->SR & USART_SR_TXE));
        USART1->DR = msg[i];
    }
    
    while (1) {
        // Xử lý lệnh khi nhận đủ
        if (uartCmdReady) {
            ProcessCommand((char*)uartRxBuffer);
            uartCmdReady = 0;
            uartRxIndex = 0;
            memset((void*)uartRxBuffer, 0, sizeof(uartRxBuffer));
        }
    }
}

// ========== SYSTEM CLOCK: 72MHz ==========
void SystemClock_Config(void) {
    // Enable HSE
    RCC->CR |= RCC_CR_HSEON;
    while (!(RCC->CR & RCC_CR_HSERDY));
    
    // Configure Flash latency
    FLASH->ACR |= FLASH_ACR_LATENCY_2;
    
    // PLL: HSE * 9 = 72MHz
    RCC->CFGR |= RCC_CFGR_PLLSRC | RCC_CFGR_PLLMULL9;
    RCC->CR |= RCC_CR_PLLON;
    while (!(RCC->CR & RCC_CR_PLLRDY));
    
    // APB1: 36MHz, APB2: 72MHz
    RCC->CFGR |= RCC_CFGR_PPRE1_DIV2;
    
    // Switch to PLL
    RCC->CFGR |= RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);
}

// ========== GPIO CONFIG ==========
void GPIO_Config(void) {
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN | RCC_APB2ENR_AFIOEN;
    
    // PA9 (TX) - Alternate Push-Pull 50MHz
    GPIOA->CRH &= ~(0xF << 4);
    GPIOA->CRH |= (0xB << 4);
    
    // PA10 (RX) - Input Floating
    GPIOA->CRH &= ~(0xF << 8);
    GPIOA->CRH |= (0x4 << 8);
    
    // PB1 (TIM3_CH4) - Alternate Push-Pull 50MHz
    GPIOB->CRL &= ~(0xF << 4);
    GPIOB->CRL |= (0xB << 4);
}

// ========== USART1 CONFIG ==========
void USART1_Config(void) {
    RCC->APB2ENR |= RCC_APB2ENR_USART1EN;
    
    // Baud rate: 72MHz / 115200 = 625 = 0x271
    USART1->BRR = 0x271;
    
    // Enable USART, TX, RX, RXNE interrupt
    USART1->CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE | USART_CR1_RXNEIE;
    
    // Enable USART1 interrupt
    NVIC_EnableIRQ(USART1_IRQn);
}

// ========== TIM3 PWM CONFIG (50Hz) ==========
void TIM3_PWM_Config(void) {
    RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;
    
    // TIM3 clock = 72MHz (APB1 x2 vì APB1 prescaler != 1)
    // Prescaler: 72-1 → 1MHz tick
    TIM3->PSC = 72 - 1;
    
    // ARR: 20000 → 20ms period (50Hz)
    TIM3->ARR = SERVO_PERIOD - 1;
    
    // CH4 PWM mode 1
    TIM3->CCMR2 |= TIM_CCMR2_OC4M_1 | TIM_CCMR2_OC4M_2 | TIM_CCMR2_OC4PE;
    
    // Enable CH4 output
    TIM3->CCER |= TIM_CCER_CC4E;
    
    // CCR4 = 1500 (1.5ms = 90°)
    TIM3->CCR4 = 1500;
    
    // Enable counter
    TIM3->CR1 |= TIM_CR1_CEN;
}

// ========== SET SERVO ANGLE ==========
void Servo_SetAngle(uint16_t angle) {
    if (angle > 180) angle = 180;
    
    // Map 0-180° → 1000-2000us
    uint16_t pulse = SERVO_MIN_PULSE + (angle * (SERVO_MAX_PULSE - SERVO_MIN_PULSE) / 180);
    TIM3->CCR4 = pulse;
}

// ========== PROCESS COMMAND ==========
void ProcessCommand(char* cmd) {
    // Format: CMD:SERVO:<angle>\n
    if (strncmp(cmd, "CMD:SERVO:", 10) == 0) {
        int angle = atoi(cmd + 10);
        
        if (angle >= 0 && angle <= 180) {
            Servo_SetAngle(angle);
            
            // Echo back
            char response[32];
            sprintf(response, "SERVO:%d\r\n", angle);
            for (int i = 0; response[i] != '\0'; i++) {
                while (!(USART1->SR & USART_SR_TXE));
                USART1->DR = response[i];
            }
        }
    }
}

// ========== USART1 IRQ HANDLER ==========
void USART1_IRQHandler(void) {
    if (USART1->SR & USART_SR_RXNE) {
        char c = USART1->DR;
        
        if (c == '\n' || c == '\r') {
            if (uartRxIndex > 0) {
                uartRxBuffer[uartRxIndex] = '\0';
                uartCmdReady = 1;
            }
        } else if (uartRxIndex < sizeof(uartRxBuffer) - 1) {
            uartRxBuffer[uartRxIndex++] = c;
        }
    }
}
