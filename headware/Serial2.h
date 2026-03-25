#ifndef __SERIAL2_H
#define __SERIAL2_H

#include "stm32f10x.h"
#include <stdio.h>

/**
  * @brief  初始化USART2 (PA2-TX, PA3-RX)
  * @param  无
  * @retval 无
  */
void Serial2_Init(void);

/**
  * @brief  通过USART2发送一个字节数据
  * @param  Byte: 要发送的字节
  * @retval 无
  */
void Serial2_SendByte(uint8_t Byte);

/**
  * @brief  通过USART2发送一个字符串
  * @param  String: 字符串首地址
  * @retval 无
  */
void Serial2_SendString(char *String);

/**
  * @brief  串口2格式化打印函数 (类似printf)
  * @param  format: 格式化字符串
  * @param  ...: 可变参数列表
  * @retval 无
  */
void Serial2_Printf(char *format, ...);

#endif