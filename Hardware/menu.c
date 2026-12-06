#include "stm32f10x.h"                  // Device header
#include "MyRTC.h"
#include "OLED.h"
#include "Key.h"
#include "LED.h"
#include "settime.h"
#include "menu.h"
#include "Timer.h"
#include "Delay.h"
#include <math.h>
#include "MPU6050.h"
#include "dino.h"
#include "AD.h"
#include "pedometer.h"

uint8_t KeyNum;

void Peripheral_Init()
{
	MyRTC_Init();
	Key_Init();
	LED_Init();
	Timer_Init();
	OLED_Init();
	MPU6050_Init();
	AD_Init();
	Pedometer_Init();
}


//-------------------------------------时钟首页UI---------------------------------------------
uint16_t ADValue;
float VBAT;
int battery_capacity;
uint32_t Step;
void Show_VBAT(void)
{
	int sum = 0;
	for(int i = 0; i < 3000; i++)
	{
		ADValue = AD_GetValue();
		sum += ADValue;
	}
	ADValue = sum / 3000;
	
	VBAT = (float)ADValue / 4095 * 3.3;
	
	battery_capacity = (ADValue - 3276) * 100 / 819;
	if(battery_capacity < 0)battery_capacity = 0;
	
	
//	OLED_ShowNum(64, 0, ADValue, 4, OLED_6X8);
	OLED_ShowNum(85, 4, battery_capacity, 3, OLED_6X8);
//	OLED_Printf(64, 8, OLED_6X8, "VBAT:%.2f", VBAT);
	OLED_ShowChar(103, 4, '%', OLED_6X8);
	                   
	if(battery_capacity == 100)OLED_ShowImage(110, 0, 16, 16, battery);
	else if(battery_capacity >= 10 && battery_capacity < 100)
	{
		OLED_ShowImage(110, 0, 16, 16, battery);
		OLED_ClearArea((112 + battery_capacity / 10), 5, (10 - battery_capacity / 10), 6);
		OLED_ClearArea(85, 4, 6, 8);
	}
	
	else
	{
		OLED_ShowImage(110, 0, 16, 16, battery);
		OLED_ClearArea(112, 5, 10, 6);
		OLED_ClearArea(85, 4, 12, 8);
	}
}

void Show_Clock_UI()
{
	Show_VBAT();
	MyRTC_ReadTime();
	Step = Pedometer_GetStep();
	OLED_Printf(0, 0, OLED_6X8, "%d-%d-%d", MyRTC_Time[0], MyRTC_Time[1], MyRTC_Time[2]);
	OLED_Printf(16, 16, OLED_12X24, "%02d:%02d:%02d", MyRTC_Time[3], MyRTC_Time[4], MyRTC_Time[5]);
	OLED_ShowString(0, 48, "菜单", OLED_8X16);
	OLED_ShowString(96, 48, "设置", OLED_8X16);
	OLED_ShowNum(46, 48, Step, 5, OLED_8X16);
}


int clkflag = 1;

int First_Page_Choose(void)
{
	while(1)
	{
		KeyNum = Key_GetNum();
		
		if(KeyNum==1)//上一项
		{
			clkflag--;
			if(clkflag<=0)clkflag = 2;
		}
		else if(KeyNum==2)//下一项
		{
			clkflag++;
			if(clkflag>=3)clkflag = 1;
		}
		else if(KeyNum==3)//确认
		{
			OLED_Clear();
			OLED_Update();
			return clkflag;
		}
		
		else if(KeyNum==4)//
		{
			GPIO_ResetBits(GPIOB, GPIO_Pin_13);
			GPIO_SetBits(GPIOB, GPIO_Pin_12);
		}

		switch(clkflag)
			{
				case 1:
					Show_Clock_UI();
					OLED_ReverseArea(0,48,32,16);
					OLED_Update();
					break;
				
				case 2:
					Show_Clock_UI();
					OLED_ReverseArea(96,48,32,16);
					OLED_Update();
					break;
			}
	}
}

//----------------------------------设置界面---------------------------------------------
void Show_SettingPage_UI(void)
{
	OLED_ShowImage(0, 0, 16, 16, Return);
	OLED_ShowString(0, 16, "日期和时间", OLED_8X16);
	
}

int setflag = 1;

int SettingPage(void)
{
	while(1)
	{
		KeyNum = Key_GetNum();
		uint8_t setflag_temp = 0;
		
		if(KeyNum==1)//上一项
		{
			setflag--;
			if(setflag<=0)setflag = 2;
		}
		else if(KeyNum==2)//下一项
		{
			setflag++;
			if(setflag>=3)setflag = 1;
		}
		else if(KeyNum==3)//确认
		{
			OLED_Clear();
			OLED_Update();
			setflag_temp = setflag;
		}
		
		if(setflag_temp == 1){OLED_Clear();return 0;}
		else if(setflag_temp == 2){SetTimePage();}
		
		switch(setflag)
			{
				case 1:
					Show_SettingPage_UI();
					OLED_ReverseArea(0,0,16,16);
					OLED_Update();
					break;
				
				case 2:
					Show_SettingPage_UI();
					OLED_ReverseArea(0,16,80,16);
					OLED_Update();
					break;
			}
		}
}

//----------------------------------滑动菜单界面---------------------------------------------
uint8_t pre_selection;	//上次选择的选项
uint8_t target_selection;	//目标选项
uint8_t x_pre = 48;	//现在的x轴坐标
uint8_t Speed = 4;	//移动到速度；
uint8_t move_flag;	//开始移动的标志位，1开始，0停止

void Menu_Animation(void)//菜单滑动函数
{
	OLED_Clear();
	OLED_ShowImage(42, 10, 44, 44, Frame);
	
	if(pre_selection == target_selection)		// 新增：目标与当前相同，直接结束动画
	{
		move_flag = 0;
	}
	else if(pre_selection < target_selection)
	{
		x_pre -= Speed;
		if(x_pre == 0)
		{
			pre_selection++;
			move_flag = 0;
			x_pre = 48;
		}
	}
	else if(pre_selection > target_selection)
	{
		x_pre += Speed;
		if(x_pre == 96)
		{
			pre_selection--;
			move_flag = 0;
			x_pre = 48;
		}
	}
	
	if(pre_selection >= 1)
		OLED_ShowImage(x_pre - 48, 16, 32, 32, Menu_Graph[pre_selection - 1]);
	if(pre_selection >= 2)
		OLED_ShowImage(x_pre - 96, 16, 32, 32, Menu_Graph[pre_selection - 2]);
	
	OLED_ShowImage(x_pre, 16, 32, 32, Menu_Graph[pre_selection]);
	OLED_ShowImage(x_pre + 48, 16, 32, 32, Menu_Graph[pre_selection + 1]);
	OLED_ShowImage(x_pre + 96, 16, 32, 32, Menu_Graph[pre_selection + 2]);
	
	OLED_Update();
}

void Set_Selection(uint8_t move_flag, uint8_t Pre_Selection, uint8_t Target_Selection)
{
	if(move_flag == 1)
	{
		pre_selection = Pre_Selection;
		target_selection = Target_Selection;
	}
	Menu_Animation();
}

void MenuToFunction(void)
{
	for(uint8_t i = 0; i <= 6; i++)
	{
		OLED_Clear();
		if(pre_selection >= 1)
		OLED_ShowImage(x_pre - 48, 16 + 8 * i, 32, 32, Menu_Graph[pre_selection - 1]);
	
		OLED_ShowImage(x_pre, 16 + 8 * i, 32, 32, Menu_Graph[pre_selection]);
		OLED_ShowImage(x_pre + 48, 16 + 16 + 8 * i, 32, 32, Menu_Graph[pre_selection + 1]);
		
		OLED_Update();
	}
	
}

void MenuOffFunction(void)
{
    for (uint8_t i = 0; i <= 6; i++)
    {
        OLED_Clear();
        if (pre_selection >= 1)
            OLED_ShowImage(x_pre - 48, 64 - 8 * i, 32, 32, Menu_Graph[pre_selection - 1]);
        
        OLED_ShowImage(x_pre, 64 - 8 * i, 32, 32, Menu_Graph[pre_selection]);
        OLED_ShowImage(x_pre + 48, 64 - 8 * i + 16, 32, 32, Menu_Graph[pre_selection + 1]);
        

    }
	OLED_Clear();
    OLED_Update();
}

int menuflag = 1;
int MenuPage(void)
{
	move_flag = 1;
	uint8_t Directflag = 2;//置1表示移动到上一项，2反之
	while(1)
	{
		KeyNum = Key_GetNum();
		uint8_t menuflag_temp = 0;
		
		if(KeyNum==1)//上一项
		{
			Directflag = 1;
			move_flag = 1;
			
			//---- 新增：从返回键（0）循环到水平仪（6）的直接跳转 ----
			if(menuflag == 1)   // 当前实际显示索引为0（返回键）
			{
				Set_Selection(move_flag, 6, 6);  // 直接显示水平仪，无滑动动画
				menuflag = 7;                     // 更新映射关系
				continue;                         // 跳过本次循环后续的通用动画选择
			}
			//----------------------------------------------------
			
			menuflag--;
			if(menuflag == 0) menuflag = 7;   // 常规边界保护（目前不会触发，但保留）
		}
		else if(KeyNum==2)//下一项
		{
			Directflag = 2;
			move_flag = 1;
			menuflag++;
			if(menuflag>=8)menuflag = 1;
		}
		else if(KeyNum==3)//确认
		{
			OLED_Clear();
			OLED_Update();
			menuflag_temp = menuflag;
		}
		
		if(menuflag_temp == 1){MenuOffFunction();return 0;}
		else if(menuflag_temp == 2){MenuToFunction();StopWatchPage();}
		else if(menuflag_temp == 3){MenuToFunction();LED();}
		else if(menuflag_temp == 4){MenuToFunction();Game_Choose();}
		else if(menuflag_temp == 5){MenuToFunction();MPU6050_Choose();}
		else if(menuflag_temp == 6){MenuToFunction();Emoji();}
		else if(menuflag_temp == 7){MenuToFunction();Gradienter();}
		
		if(menuflag == 1)
		{
			if(Directflag == 1)Set_Selection(move_flag, 1, 0);
			else if(Directflag == 2)Set_Selection(move_flag , 0, 0);
		}
		else
		{
			if(Directflag == 1)Set_Selection(move_flag, menuflag, menuflag - 1);
		    else if(Directflag == 2)Set_Selection(move_flag , menuflag - 2, menuflag - 1);
		}
	}
}

//----------------------------------秒表---------------------------------------------
uint8_t hour, min, sec;
void StopWatch_UI(void)
{
	OLED_ShowImage(0, 0, 16, 16, Return);
	OLED_Printf(32, 20, OLED_8X16, "%02d:%02d:%02d:", hour, min, sec);
	OLED_ShowString(8, 44, "开始", OLED_8X16);
	OLED_ShowString(48, 44, "暂停", OLED_8X16);
	OLED_ShowString(88, 44, "清除", OLED_8X16);
}

uint8_t starttiming_flag;
void StopWatch_Tick(void)//放置于中断函数中，用于计时
{
	static uint16_t Count;
	Count++;
	if(Count >= 1000)
	{
		Count = 0;
		sec++;
		if(sec >= 60)
		{
			sec = 0;
			min++;
			if(min >= 60)
			{
				min = 0;
				hour++;
				if(hour >= 99)hour = 0;
			}
		}
	}
}
uint8_t StopWatchflag;
int StopWatchPage(void)
{
    while(1)
    {
        KeyNum = Key_GetNum();

        // 用于存储本次确认的选项（每次循环自动清零，防止重复触发）
        uint8_t StopWatch_temp = 0;

        if(KeyNum == 1)  // 上一项（光标移动）
        {
            StopWatchflag--;
            if(StopWatchflag < 1)  StopWatchflag = 4;
        }
        else if(KeyNum == 2)  // 下一项（光标移动）
        {
            StopWatchflag++;
            if(StopWatchflag > 4)  StopWatchflag = 1;
        }
        else if(KeyNum == 3)  // 确认键
        {
            StopWatch_temp = StopWatchflag;   // 记录当前选中的功能
        }

        // ========== 根据确认结果执行操作 ==========
        if(StopWatch_temp == 1)  // 返回
        {
            OLED_Clear();
            OLED_Update();
			MenuOffFunction();
            return 0;            // 退出秒表界面
        }
        else if(StopWatch_temp == 2)  // 开始计时
        {
            starttiming_flag = 1;      // 开启计时
            // 可选：为了让操作更流畅，自动将光标移到“暂停”上
            StopWatchflag = 3;
        }
        else if(StopWatch_temp == 3)  // 暂停计时
        {
            starttiming_flag = 0;      // 暂停计时
            // 暂停后光标自动移到“开始”上，方便继续
            StopWatchflag = 2;
        }
        else if(StopWatch_temp == 4)  // 重置计时
        {
            starttiming_flag = 0;
            hour = 0;
            min = 0;
            sec = 0;
            // 重置后光标回到“开始”
            StopWatchflag = 2;
        }

        // ========== 更新界面（只负责显示，不修改任何状态） ==========
        StopWatch_UI();
        switch(StopWatchflag)
        {
            case 1:  // 高亮返回图标
                OLED_ReverseArea(0, 0, 16, 16);
                break;
            case 2:  // 高亮“开始”按钮
                OLED_ReverseArea(8, 44, 32, 16);
                break;
            case 3:  // 高亮“暂停”按钮
                OLED_ReverseArea(48, 44, 32, 16);
                break;
            case 4:  // 高亮“重置”按钮
                OLED_ReverseArea(88, 44, 32, 16);
                break;
        }
        OLED_Update();
    }
}
//----------------------------------手电筒---------------------------------------------
void LED_UI(void)
{
	OLED_ShowImage(0, 0, 16, 16, Return);
	OLED_ShowString(20, 20, "OFF", OLED_12X24);
	OLED_ShowString(72, 20, "ON", OLED_12X24);
}

uint8_t LEDflag;
int LED(void)
{
	while(1)
    {
        KeyNum = Key_GetNum();

        // 用于存储本次确认的选项（每次循环自动清零，防止重复触发）
        uint8_t LEDflag_temp = 0;

        if(KeyNum == 1)  // 上一项（光标移动）
        {
            LEDflag--;
            if(LEDflag < 1)  LEDflag = 3;
        }
        else if(KeyNum == 2)  // 下一项（光标移动）
        {
            LEDflag++;
            if(LEDflag > 3)  LEDflag = 1;
        }
        else if(KeyNum == 3)  // 确认键
        {
            LEDflag_temp = LEDflag;   // 记录当前选中的功能
        }

        // ========== 根据确认结果执行操作 ==========
        if(LEDflag_temp == 1)  // 返回
        {
            OLED_Clear();
            OLED_Update();
			MenuOffFunction();
            return 0;            
        }
        else if(LEDflag_temp == 2)  //ON
        {
            LED1_ON();
        }
        else if(LEDflag_temp == 3)  //OFF
        {
            LED1_OFF();
        }

        // ========== 更新界面（只负责显示，不修改任何状态） ==========
        LED_UI();
        switch(LEDflag)
        {
            case 1:  // 高亮返回图标
                OLED_ReverseArea(0, 0, 16, 16);
                break;
            case 2:  // 高亮“ON”按钮
                OLED_ReverseArea(20, 20, 36, 24);
                break;
            case 3:  // 高亮“OFF”按钮
                OLED_ReverseArea(72, 20, 24, 24);
                break;
        }
        OLED_Update();
    }
}
//----------------------------------MPU6050姿态解算---------------------------------------------
#define GYRO_LSB_PER_DPS 16.4f	//±2000°/s量程对应灵敏度 16.4 LSB/(°/s)
int16_t ax, ay, az, gx, gy, gz;	//6050测得的三轴加速度和角速度
float roll_g, pitch_g;	//陀螺仪积分欧拉角
float roll_a, pitch_a;	//加速度计解算欧拉角
float Roll, Pitch;		//互补滤波后的双轴欧拉角
float a = 0.9f;	//互补滤波系数
float Delta_t = 0.005f;	//采样周期
double pi = 3.1415927;

void MPU6050_Calculation(void)
{
	Delay_ms(5);
	MPU6050_GetData(&ax, &ay, &az, &gx, &gy, &gz);
	
	//通过陀螺仪解算双轴欧拉角（先按灵敏度换算为°/s）
	roll_g = Roll + ((float)gx / GYRO_LSB_PER_DPS) * Delta_t;
	pitch_g = Pitch + ((float)gy / GYRO_LSB_PER_DPS) * Delta_t;
	
	//通过加速度计解算欧拉角
	pitch_a = atan2((-1) * ax, az) * 180 / pi;
	roll_a = atan2(ay, az) * 180 / pi;
	
	//通过互补滤波进行数据融合（六轴无磁力计，仅解算Roll/Pitch双轴）
	Roll = a * roll_g + (1.0f - a) * roll_a;
	Pitch = a * pitch_g + (1.0f - a) * pitch_a;
}

void Show_MPU6050_UI(void)
{
	OLED_ShowImage(0, 0, 16, 16, Return);
	OLED_Printf(0, 16, OLED_8X16, "Roll:%.2f", Roll);
	OLED_Printf(0, 32, OLED_8X16, "Pitch:%.2f", Pitch);
}

int MPU6050_Choose(void)
{
	while(1)
	{
		KeyNum = Key_GetNum();
		if(KeyNum == 3)
		{
			OLED_Clear();
			OLED_Update();
			MenuOffFunction();
			return 0;
		}
		
		OLED_Clear();
		MPU6050_Calculation();
		Show_MPU6050_UI();
		OLED_ReverseArea(0, 0, 16, 16);
		OLED_Update();
	}
}
//----------------------------------游戏---------------------------------------------
void ShowGmae_UI(void)
{
	OLED_ShowImage(0, 0, 16, 16, Return);
	OLED_ShowString(0, 16, "谷歌小恐龙", OLED_8X16);
}

uint8_t Game_flag =1;
int Game_Choose(void)
{
	while(1)
	{
		KeyNum = Key_GetNum();
		uint8_t Game_flag_temp = 0;
		if(KeyNum == 1)
		{
			Game_flag --;
			if(Game_flag <= 0)Game_flag = 2;
		}
		
		else if(KeyNum == 2)
		{
			Game_flag ++;
			if(Game_flag >= 3)Game_flag = 1;
		}
		
		else if(KeyNum == 3)
		{
			OLED_Clear();
			OLED_Update();
			Game_flag_temp = Game_flag;
		}
		
		if(Game_flag_temp == 1){MenuOffFunction();return 0;}
		else if(Game_flag_temp == 2){MenuToFunction();DinoGame_Pos_Init();DinoGmae_Animation();}
		
		switch(Game_flag)
		{
			case 1:
				ShowGmae_UI();
				OLED_ReverseArea(0, 0, 16, 16);
				OLED_Update();
				break;
			
			case 2:
				ShowGmae_UI();
				OLED_ReverseArea(0, 16, 80, 16);
				OLED_Update();
				break;
		}
			
	}
}
//----------------------------------动态表情包---------------------------------------------
void Show_Emoji_UI(void)
{
	for(uint8_t i = 0; i < 3; i++)
	{
		OLED_Clear();
		OLED_ShowImage(30, 10 + i, 16, 16, EyeBrow[0]);
		OLED_ShowImage(82, 10 + i, 16, 16, EyeBrow[1]);
		OLED_DrawEllipse(40, 32, 6, 6 - i, 1);
		OLED_DrawEllipse(88, 32, 6, 6 - i, 1);
		OLED_ShowImage(54, 40, 20, 20, mouth);
		OLED_Update();
		Delay_ms(100);
	}

		for(uint8_t i = 0; i < 3; i++)
	{
		OLED_Clear();
		OLED_ShowImage(30, 12 - i, 16, 16, EyeBrow[0]);
		OLED_ShowImage(82, 12 - i, 16, 16, EyeBrow[1]);
		OLED_DrawEllipse(40, 32, 6, 4 + i, 1);
		OLED_DrawEllipse(88, 32, 6, 4 + i, 1);
		OLED_ShowImage(54, 40, 20, 20, mouth);
		OLED_Update();
		Delay_ms(100);
	}
	
	Delay_ms(500);
}

int Emoji(void)
{
	while(1)
	{
		KeyNum = Key_GetNum();
		if(KeyNum == 3)
		{
			OLED_Clear();
			OLED_Update();
			MenuOffFunction();
			return 0;
		}
		
		Show_Emoji_UI();
	}

}
//----------------------------------水平仪---------------------------------

void Show_Gradienter_UI(void)
{
	MPU6050_Calculation();
	OLED_DrawCircle(64,32,30,0);
	OLED_DrawCircle(64-Roll,32+Pitch,4,1);
}

int Gradienter(void)
{
	while(1)
	{
		KeyNum=Key_GetNum();
		if(KeyNum==3)
		{
			OLED_Clear();
			OLED_Update();
			MenuOffFunction();
			return 0;
		}
		OLED_Clear();
		Show_Gradienter_UI();
		OLED_Update();
	}
}


