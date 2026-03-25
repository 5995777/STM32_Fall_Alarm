#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "OLED.h"
#include "MPU6050.h"
#include "MIC.h"
#include "Buzzer.h"
#include "ESP32.h"
#include "Serial2.h"
#include <math.h>
#include <stdio.h>

// Fall Detection States
typedef enum {
    STATE_NORMAL,
    STATE_WEIGHTLESS,
    STATE_IMPACT,
    STATE_STATIONARY,
    STATE_FALL_DETECTED
} FallState;

FallState currentState = STATE_NORMAL;
uint32_t stateTimer = 0;
uint8_t fallAlarmFlag = 0;

int16_t AccX, AccY, AccZ;
int16_t GyroX, GyroY, GyroZ;

float ax, ay, az;
float gx, gy, gz;
float svm;
float gyro_sum;
uint16_t mic_val;

// Thresholds
#define THRESH_WEIGHTLESS       0.6f     // 检测失重（自由落体），建议 0.5~0.7
#define THRESH_IMPACT           2.8f     // ← 关键修改！匹配你 3.28 的峰值
#define THRESH_STATIONARY_UPPER 1.3f     // 静止上限（可微调）
#define THRESH_STATIONARY_LOWER 0.7f     // 静止下限（可微调）
#define THRESH_GYRO_STATIONARY  30.0f    // 保持不变（等你提供陀螺仪波形再调）
#define THRESH_MIC_IMPACT 10000  // I2S 16-bit max is 32767

// Timing constraints (in 10ms ticks)
#define TIME_WEIGHTLESS_MAX 100 // 1s
#define TIME_IMPACT_MAX     50  // 0.5s
#define TIME_STATIONARY_MIN 200 // 2s

int main(void)
{
	OLED_Init();
	MPU6050_Init();
	MIC_Init();
	Buzzer_Init();
	ESP32_Init();
	
	OLED_ShowString(1, 1, "Fall Detection");
	OLED_ShowString(2, 1, "ESP32 Bridge Run");
	Delay_ms(2000);
	OLED_Clear();
	Serial2_Init();
	
	while(1)
	{
		MPU6050_GetData(&AccX, &AccY, &AccZ, &GyroX, &GyroY, &GyroZ);
		mic_val =MIC_GetValue();
		
		// 转换原始数据
		ax = AccX / 2048.0f;
		ay = AccY / 2048.0f;
		az = AccZ / 2048.0f;
		gx = GyroX / 16.4f;
		gy = GyroY / 16.4f;
		gz = GyroZ / 16.4f;
		
		svm = sqrt(ax*ax + ay*ay + az*az);
		gyro_sum = fabs(gx) + fabs(gy) + fabs(gz);
		
		// --- 【关键：取消注释并启用串口调试】 ---
		// 格式：svm(通道0), 麦克风(通道1), 状态机编号(通道2)
		// 注意：这里把 mic_val 转为 float 方便在 VOFA+ 里对齐量程
		Serial2_Printf("%f,%f,%d\n", svm, (float)mic_val, currentState);
		
		// OLED 显示
		OLED_ShowString(1, 1, "SVM:");
		OLED_ShowNum(1, 5, (uint32_t)(svm * 100), 4);
		OLED_ShowString(2, 1, "MIC:");
		OLED_ShowNum(2, 5, mic_val, 4);
		OLED_ShowString(3, 1, "ST:"); // 显示当前状态编号，方便调试
		OLED_ShowNum(3, 5, currentState, 1);
		
		// Fall Detection State Machine
		switch(currentState)
		{
			case STATE_NORMAL:
				if (svm < THRESH_WEIGHTLESS) {
					currentState = STATE_WEIGHTLESS;
					stateTimer = 0;
				}
				break;
				
			case STATE_WEIGHTLESS:
				stateTimer++;
				if (mic_val > THRESH_MIC_IMPACT) {
					currentState = STATE_IMPACT;
					stateTimer = 0;
				} else if (stateTimer > TIME_WEIGHTLESS_MAX) {
					currentState = STATE_NORMAL;
				}
				break;
				
			case STATE_IMPACT:
				stateTimer++;
				if (svm > THRESH_STATIONARY_LOWER && svm < THRESH_STATIONARY_UPPER && gyro_sum < THRESH_GYRO_STATIONARY) {
					currentState = STATE_STATIONARY;
					stateTimer = 0;
				} else if (stateTimer > TIME_IMPACT_MAX) {
					currentState = STATE_NORMAL;
				}
				break;
				
			case STATE_STATIONARY:
				stateTimer++;
				if (svm < THRESH_STATIONARY_LOWER || svm > THRESH_STATIONARY_UPPER || gyro_sum > THRESH_GYRO_STATIONARY) {
					currentState = STATE_NORMAL;
				} else if (stateTimer > TIME_STATIONARY_MIN) {
					currentState = STATE_FALL_DETECTED;
					stateTimer = 0; // 重置计时器用于报警持续时间
				}
				break;
				
			case STATE_FALL_DETECTED:
				// --- 【优化：非阻塞报警】 ---
				// 这样在报警时，VOFA+ 的波形依然会流动，不会卡死
				fallAlarmFlag = 1;
				OLED_ShowString(4, 1, "ALARM: FALL!   ");
				Buzzer_ON();
				
				// 只在刚进入状态时发送一次云端指令，防止重复发送
				if (stateTimer == 0) {
					ESP32_Publish("{\"params\":{\"FallStatus\":1}}");
				}
				
				stateTimer++;
				if (stateTimer > 500) { // 500 * 10ms = 5秒
					Buzzer_OFF();
					OLED_ShowString(4, 1, "                ");
					fallAlarmFlag = 0;
					currentState = STATE_NORMAL;
				}
				break;
		}
    
    Delay_ms(10); // 10ms tick
	}
}
