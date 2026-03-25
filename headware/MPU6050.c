#include "stm32f10x.h"                  // Device header
#include "MyI2C.h"
#include "MPU6050.h"

#define MPU6050_ADDRESS		0xD0

void MPU6050_WriteReg(uint8_t RegAddress, uint8_t Data)
{
	MyI2C_Start();
	MyI2C_SendByte(MPU6050_ADDRESS);
	MyI2C_ReceiveAck();
	MyI2C_SendByte(RegAddress);
	MyI2C_ReceiveAck();
	MyI2C_SendByte(Data);
	MyI2C_ReceiveAck();
	MyI2C_Stop();
}

uint8_t MPU6050_ReadReg(uint8_t RegAddress)
{
	uint8_t Data;
	
	MyI2C_Start();
	MyI2C_SendByte(MPU6050_ADDRESS);
	MyI2C_ReceiveAck();
	MyI2C_SendByte(RegAddress);
	MyI2C_ReceiveAck();
	
	MyI2C_Start();
	MyI2C_SendByte(MPU6050_ADDRESS | 0x01);
	MyI2C_ReceiveAck();
	Data = MyI2C_ReceiveByte();
	MyI2C_SendAck(1);
	MyI2C_Stop();
	
	return Data;
}

void MPU6050_Init(void)
{
	MyI2C_Init();
	MPU6050_WriteReg(0x6B, 0x01);		// PWR_MGMT_1: Clock from X gyro
	MPU6050_WriteReg(0x6C, 0x00);		// PWR_MGMT_2: Enable all axes
	MPU6050_WriteReg(0x19, 0x09);		// SMPLRT_DIV: Sample Rate = 100Hz
	MPU6050_WriteReg(0x1A, 0x06);		// CONFIG: DLPF config
	MPU6050_WriteReg(0x1B, 0x18);		// GYRO_CONFIG: +/- 2000 deg/s
	MPU6050_WriteReg(0x1C, 0x18);		// ACCEL_CONFIG: +/- 16g
}

uint8_t MPU6050_GetID(void)
{
	return MPU6050_ReadReg(0x75);
}

void MPU6050_GetData(int16_t *AccX, int16_t *AccY, int16_t *AccZ, 
						int16_t *GyroX, int16_t *GyroY, int16_t *GyroZ)
{
	uint8_t DataH, DataL;
	
	DataH = MPU6050_ReadReg(0x3B);
	DataL = MPU6050_ReadReg(0x3C);
	*AccX = (DataH << 8) | DataL;
	
	DataH = MPU6050_ReadReg(0x3D);
	DataL = MPU6050_ReadReg(0x3E);
	*AccY = (DataH << 8) | DataL;
	
	DataH = MPU6050_ReadReg(0x3F);
	DataL = MPU6050_ReadReg(0x40);
	*AccZ = (DataH << 8) | DataL;
	
	DataH = MPU6050_ReadReg(0x43);
	DataL = MPU6050_ReadReg(0x44);
	*GyroX = (DataH << 8) | DataL;
	
	DataH = MPU6050_ReadReg(0x45);
	DataL = MPU6050_ReadReg(0x46);
	*GyroY = (DataH << 8) | DataL;
	
	DataH = MPU6050_ReadReg(0x47);
	DataL = MPU6050_ReadReg(0x48);
	*GyroZ = (DataH << 8) | DataL;
}
