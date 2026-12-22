#include "pixy_uart.h"
#include <Arduino.h>
#include "board_pins.h"

static volatile uint32_t bytesIn = 0, replies = 0;

uint32_t pixyUartBytesIn() { return bytesIn; }
uint32_t pixyUartReplies() { return replies; }

static void uartTask(void* arg) {
  static uint8_t reply[PixyProtocol::kMaxReply];
  PixyProtocol protocol(*static_cast<Device*>(arg));
  for (;;) {
    while (Serial1.available()) {
      size_t n = protocol.feed((uint8_t)Serial1.read(), reply, sizeof reply);
      bytesIn = bytesIn + 1;
      if (n) {
        Serial1.write(reply, n);
        replies = replies + 1;
      }
    }
    vTaskDelay(1);
  }
}

void pixyUartBegin(Device& device, uint32_t baud) {
  Serial1.setTxBufferSize(512);
  Serial1.begin(baud, SERIAL_8N1, kPixyRx, kPixyTx);
  Serial1.setRxFIFOFull(1);  // hand over bytes as they arrive
  xTaskCreatePinnedToCore(uartTask, "pixy_uart", 4096, &device, 10, nullptr, 0);
}
