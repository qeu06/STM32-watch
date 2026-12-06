#include "stm32f10x.h"                  // Device header
#include "Key.h"
#include "MyRTC.h"
#include "OLED.h"

void Show_Settime_FirstUI(void)
{
	OLED_ShowImage(0, 0, 16 ,16, Return);
	OLED_Printf(0, 16, OLED_8X16, "年:%4d", MyRTC_Time[0]);
	OLED_Printf(0, 32, OLED_8X16, "月:%2d", MyRTC_Time[1]);
	OLED_Printf(0, 48, OLED_8X16, "日:%2d", MyRTC_Time[2]);
}

void Show_Settime_SecondUI(void)
{
	OLED_Printf(0, 0, OLED_8X16, "时:%2d", MyRTC_Time[3]);
	OLED_Printf(0, 16, OLED_8X16, "分:%2d", MyRTC_Time[4]);
	OLED_Printf(0, 32, OLED_8X16, "秒:%2d", MyRTC_Time[5]);
}

void Change_RTC_Time(uint8_t i , uint8_t flag)//flag=1:+1  flag=0:-1
{
	if(flag == 1){MyRTC_Time[i]++;}
	else if(flag == 0){MyRTC_Time[i]--;}
}

extern uint8_t KeyNum;

int SetYear(void)
{
	while(1)
	{
		KeyNum = Key_GetNum();
		if(KeyNum == 1)//数值加1
		{
			Change_RTC_Time(0,1);
		}
		else if(KeyNum == 2)//数值加2
		{
			Change_RTC_Time(0,0);
		}
		else if(KeyNum == 3)//确认
		{
			MyRTC_SetTime();
			return 0;
		}
		Show_Settime_FirstUI();
		OLED_ReverseArea(24, 16, 32, 16);
		OLED_Update();
	}
}

int SetMonth(void)
{
	while(1)
	{
		KeyNum = Key_GetNum();
		if(KeyNum == 1)//数值加1
		{
			Change_RTC_Time(1,1);
			if(MyRTC_Time[1] >= 13){MyRTC_Time[1] = 1;}
		}
		else if(KeyNum == 2)//数值减1
		{
			Change_RTC_Time(1,0);
			if(MyRTC_Time[1] <= 0){MyRTC_Time[1] = 12;}
		}
		else if(KeyNum == 3)//确认
		{
			MyRTC_SetTime();
			return 0;
		}
		Show_Settime_FirstUI();
		OLED_ReverseArea(24, 32, 16, 16);
		OLED_Update();
	}
}

int SetDay(void)
{
	while(1)
	{
		KeyNum = Key_GetNum();
		if(KeyNum == 1)//数值加1
		{
			Change_RTC_Time(2,1);
			if(MyRTC_Time[2] >= 32){MyRTC_Time[2] = 1;}
		}
		else if(KeyNum == 2)//数值减1
		{
			Change_RTC_Time(2,0);
			if(MyRTC_Time[2] <= 0){MyRTC_Time[2] = 31;}
		}
		else if(KeyNum == 3)//确认
		{
			MyRTC_SetTime();
			return 0;
		}
		Show_Settime_FirstUI();
		OLED_ReverseArea(24, 48, 16, 16);
		OLED_Update();
	}
}

int SetHour(void)
{
	while(1)
	{
		KeyNum = Key_GetNum();
		if(KeyNum == 1)//数值加1
		{
			Change_RTC_Time(3,1);
			if(MyRTC_Time[3] >= 24){MyRTC_Time[3] = 0;}
		}
		else if(KeyNum == 2)//数值减1
		{
			Change_RTC_Time(3,0);
			if(MyRTC_Time[3] < 0){MyRTC_Time[3] = 23;}
		}
		else if(KeyNum == 3)//确认
		{
			MyRTC_SetTime();
			return 0;
		}
		Show_Settime_SecondUI();
		OLED_ReverseArea(24, 0, 16, 16);
		OLED_Update();
	}
}

int SetMin(void)
{
	while(1)
	{
		KeyNum = Key_GetNum();
		if(KeyNum == 1)//数值加1
		{
			Change_RTC_Time(4,1);
			if(MyRTC_Time[4] >= 60){MyRTC_Time[4] = 0;}
		}
		else if(KeyNum == 2)//数值减1
		{
			Change_RTC_Time(4,0);
			if(MyRTC_Time[4] < 0){MyRTC_Time[4] = 59;}
		}
		else if(KeyNum == 3)//确认
		{
			MyRTC_SetTime();
			return 0;
		}
		Show_Settime_SecondUI();
		OLED_ReverseArea(24, 16, 16, 16);
		OLED_Update();
	}
}

int SetSec(void)
{
	while(1)
	{
		KeyNum = Key_GetNum();
		if(KeyNum == 1)//数值加1
		{
			Change_RTC_Time(5,1);
			if(MyRTC_Time[5] >= 60){MyRTC_Time[5] = 0;}
		}
		else if(KeyNum == 2)//数值减1
		{
			Change_RTC_Time(5,0);
			if(MyRTC_Time[5] < 0){MyRTC_Time[5] = 59;}
		}
		else if(KeyNum == 3)//确认
		{
			MyRTC_SetTime();
			return 0;
		}
		Show_Settime_SecondUI();
		OLED_ReverseArea(24, 32, 16, 16);
		OLED_Update();
	}
}

int SetTimeflag = 1;
int SetTimePage(void)
{
	while(1)
	{
		KeyNum = Key_GetNum();
		uint8_t SetTimeflag_temp = 0;
		
		if(KeyNum==1)//上一项
		{
			SetTimeflag--;
			if(SetTimeflag<=0)SetTimeflag = 7;
		}
		else if(KeyNum==2)//下一项
		{
			SetTimeflag++;
			if(SetTimeflag>=8)SetTimeflag = 1;
		}
		else if(KeyNum==3)//确认
		{
			OLED_Clear();
			OLED_Update();
			SetTimeflag_temp = SetTimeflag;
		}
		
		if(SetTimeflag_temp == 1){return 0;}
		else if(SetTimeflag_temp ==2){SetYear();} //内填调整年的函数
		else if(SetTimeflag_temp ==3){SetMonth();} //内填调整月的函数
		else if(SetTimeflag_temp ==4){SetDay();} //内填调整日的函数
		else if(SetTimeflag_temp ==5){SetHour();} //内填调整时的函数
		else if(SetTimeflag_temp ==6){SetMin();} //内填调整分的函数
		else if(SetTimeflag_temp ==7){SetSec();} //内填调整秒的函数
		
		switch(SetTimeflag)
			{
				case 1:
					OLED_Clear();
					Show_Settime_FirstUI();
					OLED_ReverseArea(0,0,16,16);
					OLED_Update();
					break;
				
				case 2:
					OLED_Clear();
					Show_Settime_FirstUI();
					OLED_ReverseArea(0,16,16,16);
					OLED_Update();
					break;
				
				case 3:
					OLED_Clear();
					Show_Settime_FirstUI();
					OLED_ReverseArea(0,32,16,16);
					OLED_Update();
					break;
				
				case 4:
					OLED_Clear();
					Show_Settime_FirstUI();
					OLED_ReverseArea(0,48,16,16);
					OLED_Update();
					break;
				
				case 5:
					OLED_Clear();
					Show_Settime_SecondUI();
					OLED_ReverseArea(0,0,16,16);
					OLED_Update();
					break;

				case 6:
					OLED_Clear();
					Show_Settime_SecondUI();
					OLED_ReverseArea(0,16,16,16);
					OLED_Update();
					break;
				
				case 7:
					OLED_Clear();
					Show_Settime_SecondUI();
					OLED_ReverseArea(0,32,16,16);
					OLED_Update();
					break;
			}
	}
}