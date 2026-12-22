#pragma once
#include <pixy_protocol.h>

// Answers Pixy2 requests on the robot's serial wires from its own task,
// so image work never delays a reply. `device` must live forever.
void pixyUartBegin(Device& device, uint32_t baud);

// Running totals, for the status light.
uint32_t pixyUartBytesIn();
uint32_t pixyUartReplies();
