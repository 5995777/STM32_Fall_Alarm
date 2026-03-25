#include "stm32f10x.h"                  // Device header
#include "Serial.h"
#include "Delay.h"
#include <string.h>
#include <stdio.h>

void ESP32_Init(void)
{
	Serial_Init();
	// No AT commands needed anymore. The ESP32 will handle WiFi and MQTT connections automatically on its end.
	Delay_ms(2000); // Just wait a bit for ESP32 to boot up
}

void ESP32_Publish(char *payload)
{
	// Simply send the raw payload over UART.
	// The ESP32 Arduino code will read this line and publish it to the pre-configured MQTT topic.
	Serial_SendString(payload);
	Serial_SendString("\n"); // Newline acts as a delimiter for the ESP32 to know the message is complete
}
