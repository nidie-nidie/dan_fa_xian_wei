#include "Robo_Control.h"
Task_Control_t control;

// float level_to_power_limit(uint16_t level, uint16_t max_hp)
// {
//     float temp = 0;
//     switch (level)
//     {
//         case 1:
//             if(max_hp==150)
//                 temp = 60;
//             else
//                 temp = 45;
//             break;
//         case 2:
//             if(max_hp==175)
//                 temp = 65;
//             else
//                 temp = 50;
//             break;
//         case 3:
//             if(max_hp==200)
//                 temp = 70;
//             else
//                 temp = 55;
//             break;
//         case 4:
//             if(max_hp==225)
//                 temp = 75;
//             else
//                 temp = 60;
//             break;
//         case 5:
//             if(max_hp==250)
//                 temp = 80;
//             else
//                 temp = 65;
//             break;
//         case 6:
//             if(max_hp==275)
//                 temp = 85;
//             else
//                 temp = 70;
//             break;
//         case 7:
//             if(max_hp==300)
//                 temp = 90;
//             else
//                 temp = 75;
//             break;
//         case 8:
//             if(max_hp==325)
//                 temp = 95;
//             else
//                 temp = 80;
//             break;
//         case 9:
//             if(max_hp==350)
//                 temp = 100;
//             else
//                 temp = 90;
//             break;
//         case 10:
//             if(max_hp==400)
//                 temp = 100;
//             else
//                 temp = 100;
//             break;
//     }
//     return temp;
// }

float power_limit_to_speed(uint16_t power_limit)
{
	switch(power_limit)
	{
        case 45:
        case 50:
        case 55:
	        Key_Max = KEY_CHASSIS_MOVE_MAX_45_55W;				
        break;
        case 60:
        case 65:
        case 70:
            Key_Max = KEY_CHASSIS_MOVE_MAX_60_70W;				
            break;
        case 75:
        case 80:
        case 85:
			Key_Max = KEY_CHASSIS_MOVE_MAX_75_95W;								
            break;
        case 90:
        case 95:
		case 100: 
			Key_Max = KEY_CHASSIS_MOVE_MAX_90_100W;			
            break;
        default:
			Key_Max = KEY_CHASSIS_MOVE_MAX_45_55W;		
        break;
	}
	return Key_Max;
}

__weak void Remote_Control(void)
{
	float temp, temp1, temp2;
	Motor_t *motor;
	uint16_t level, max_hp;
	Robo_Get_Massage_Cmd("level", level);
	Robo_Get_Massage_Cmd("max_hp", max_hp);
	float RC_MOVE_MAX = power_limit_to_speed(level_to_power_limit(level, max_hp));
#define RC_MOVE_SENSITIVITY (RC_MOVE_MAX / 660.0f)
#define RC_ADD_SENSITIVITY (1.0f / 660.0f)
	// 移动
	temp = (RC_Ctrl.rc.ch1 - DR16_RC_OFFSET) * RC_MOVE_SENSITIVITY;
	temp1 = -(RC_Ctrl.rc.ch0 - DR16_RC_OFFSET) * RC_MOVE_SENSITIVITY;
	// 移动速度归一化
	temp2 = math_sqrt(temp * temp + temp1 * temp1);
	if (temp2 > RC_MOVE_MAX)
	{
		temp2 = RC_MOVE_MAX / temp2;
		temp *= temp2;
		temp1 *= temp2;
	}
	Robo_Push_Massage_Cmd("Set_Move_X_Speed", temp);
	Robo_Push_Massage_Cmd("Set_Move_Y_Speed", temp1);
	// 云台yaw跟随
	Robo_Get_Massage_Cmd("Set_Gimbal_Yaw_Angle", temp);
	temp -= (RC_Ctrl.rc.ch2 - DR16_RC_OFFSET) * 2 * PI / 1024.0f * 0.001f;
	if (temp >= PI)
		temp -= 2 * PI;
	else if (temp < -PI)
		temp += 2 * PI;
	Robo_Push_Massage_Cmd("Set_Gimbal_Yaw_Angle", temp);
	// 云台pitch跟随
	Robo_Get_Massage_Cmd("Set_Gimbal_Pitch_Angle", temp);
	temp += (RC_Ctrl.rc.ch3 - DR16_RC_OFFSET) * 2 * PI / 1024.0f * 0.001f;
	if (temp >= 0.3f)
		temp = 0.3f;
	else if (temp < -0.3f)
		temp = -0.3f;
	Robo_Push_Massage_Cmd("Set_Gimbal_Pitch_Angle", temp);
	// 底盘yaw跟随
	temp = 2.7f;
	Robo_Push_Massage_Cmd("Set_Chassis_Yaw_Angle", temp);
	Robo_Get_Massage_Cmd("Gimbal_Yaw_Motor", motor);
	temp = Get_Motor_Position_Data(motor);
	
	Robo_Push_Massage_Cmd("Real_Chassis_Yaw_Angle", temp);
}
/*
void MyRegister(void)
{
	float vx=0,vy=0;
	// Robo_Get_Massage_Cmd("Set_Move_X_Speed", vx);
	// Robo_Get_Massage_Cmd("Set_Move_Y_Speed", vy);
    if(keyboard.key_W.status == Press_Hold)
		{
			//if(vx >= 0.0f)
				vx += 1;
		}
    // if(keyboard.key_W.status == Press_None)
	// 	{			
	// 		//if(vx >= 0.0f)
	// 			vx += 0;
	// 	}
    if(keyboard.key_S.status == Press_Hold)
		{
			//if(vx <= 0.0f)
				vx += -1;
		}
    // if(keyboard.key_S.status == Press_None)
	// 	{
	// 		//if(vx <= 0.0f)
	// 			vx += 0;
	// 	}
    if(keyboard.key_A.status == Press_Hold)
		{
			//if(vy >= 0.0f)
				vy += 1;
		}
    // if(keyboard.key_A.status == Press_None)
	// 	{
    //   //if(vy >= 0.0f)
	// 			vy += 0;
	// 	}
    if(keyboard.key_D.status == Press_Hold)
		{			
			//if(vy <= 0.0f)
				vy += -1;
		}
    // if(keyboard.key_D.status == Press_None)
	// 	{			
	// 		//if(vy >= 0.0f)
	// 			vy += 1;
	// 	}
    if(keyboard.mouse_press_left.status == Press_Hold)
		{			
			//Gimbal_Shoot_Fire(&keyboard.mouse_press_left);
			//flag = 9;
		}
    if(keyboard.mouse_press_left.status == Single_Clink)
		{
			//Gimbal_Single_Shot(&keyboard.mouse_press_left);
			//flag = 10;
		}
    //if(keyboard.mouse_press_right.status == Long_Press_Hold)    Start_AA();
    //if(keyboard.mouse_press_right.status == Press_None)    Stop_AA();
    if(keyboard.key_Shift.status == Single_Clink)
		{    
			//Mode_Switch(&keyboard.key_Shift);
			//flag = 11;
		}
		vx*=100;
		vy*=100;
		Robo_Push_Massage_Cmd("Set_Move_X_Speed", vx);
		Robo_Push_Massage_Cmd("Set_Move_Y_Speed", vy);
}*/

__weak void Auto_Control(void)
{
	float temp, temp1, temp2;
	Motor_t *motor;
#define Auto_MOVE_MAX 1.0f
#define Auto_MOVE_SENSITIVITY (RC_MOVE_MAX / 660.0f)
#define Auto_ADD_SENSITIVITY (1.0f / 660.0f)
	// 移动
	Robo_Get_Massage_Cmd("Forward", temp);
	Robo_Get_Massage_Cmd("Left", temp1);
	// 移动速度归一化
	temp2 = math_sqrt(temp * temp + temp1 * temp1);
	if (temp2 > Auto_MOVE_MAX)
	{
		temp2 = Auto_MOVE_MAX / temp2;
		temp *= temp2;
		temp1 *= temp2;
	}
	Robo_Push_Massage_Cmd("Set_Move_X_Speed", temp);
	Robo_Push_Massage_Cmd("Set_Move_Y_Speed", temp1);
	// 云台yaw跟随
	Robo_Get_Massage_Cmd("Set_Gimbal_Yaw_Angle", temp);
	Robo_Get_Massage_Cmd("Rotate", temp1);
	temp -= temp1;
	if (temp >= PI)
		temp -= 2 * PI;
	else if (temp < -PI)
		temp += 2 * PI;
	Robo_Push_Massage_Cmd("Set_Gimbal_Yaw_Angle", temp);
	// 云台pitch跟随
	// Robo_Get_Massage_Cmd("Set_Gimbal_Pitch_Angle", temp);
	// temp += (RC_Ctrl.rc.ch3 - DR16_RC_OFFSET) * 2 * PI / 1024.0f * 0.001f;
	// if (temp >= 21 / 360.0f * 2 * PI)
	// 	temp = 21 / 360.0f * 2 * PI;
	// else if (temp < -5 / 360.0f * 2 * PI)
	// 	temp = -5 / 360.0f * 2 * PI;
	// Robo_Push_Massage_Cmd("Set_Gimbal_Pitch_Angle", temp);
	// 底盘yaw跟随
	temp = 4.328f;
	Robo_Push_Massage_Cmd("Set_Chassis_Yaw_Angle", temp);
	Robo_Get_Massage_Cmd("Gimbal_Yaw_Motor", motor);
	temp = Get_Motor_Position_Data(motor);
	
	Robo_Push_Massage_Cmd("Real_Chassis_Yaw_Angle", temp);
}

__weak void Robo_Control_Init(void *config)
{
	float temp = 0;
	Robo_Push_Massage_Cmd("Set_Move_X_Speed", temp);
	Robo_Push_Massage_Cmd("Set_Move_Y_Speed", temp);
	Robo_Push_Massage_Cmd("Set_Gimbal_Yaw_Angle", temp);
	Robo_Push_Massage_Cmd("Set_Chassis_Yaw_Angle", temp);
	Robo_Push_Massage_Cmd("Set_Arm_X_Location",temp);
	temp = AHRS.euler_angle.roll;
	Robo_Get_Massage_Cmd("Set_Gimbal_Pitch_Angle", temp);
}
__weak void Robo_Control_Task(void *config)
{
	uint32_t temp;
	float temp_f;
	int flag;
	temp_f = AHRS.euler_angle.yaw;
	Robo_Push_Massage_Data("Set_Gimbal_Imu_Data", (void *)&AHRS.euler_angle, sizeof(AHRS.euler_angle));
	Robo_Push_Massage_Cmd("Real_Chassis_Yaw_Angle", temp_f);
	// S1控制源
	switch (RC_Ctrl.rc.s1)
	{
	case RC_S_DOWM:
		control.remote_source = Scource_None;
		temp = 0;
		robo_control_flag.remote_off = 1;
		Robo_Push_Massage_Cmd("Set_Move_X_Speed", temp);
		Robo_Push_Massage_Cmd("Set_Move_Y_Speed", temp);
		temp = Shoot_Off;
		Robo_Push_Massage_Cmd("Shoot_Mode", temp);
		flag = 0;
		Robo_Push_Massage_Cmd("Set_AA_on", flag);
		break;
	case RC_S_MID:
		control.remote_source = Scource_Remote;
		robo_control_flag.remote_off = 0;
		Remote_Control();
		flag = 0;
		Robo_Push_Massage_Cmd("Set_AA_on", flag);
		// s2模式
		switch (RC_Ctrl.rc.s2)
		{
		case RC_S_DOWM:
			temp = Shoot_Off;
			Robo_Push_Massage_Cmd("Shoot_Mode", temp);
			flag = 0;
			Robo_Push_Massage_Cmd("Set_AA_on", flag);
			break;
		case RC_S_MID:
			temp = Shoot_Ready;
			Robo_Push_Massage_Cmd("Shoot_Mode", temp);
			flag = 0;
			Robo_Push_Massage_Cmd("Set_AA_on", flag);
			break;
		case RC_S_UP:
			temp = Shoot_Fire;
			Robo_Push_Massage_Cmd("Shoot_Mode", temp);
			flag = 0;
			Robo_Push_Massage_Cmd("Set_AA_on", flag);
			break;
		default:
			break;
		}
		break;
	case RC_S_UP:
		control.remote_source = Scource_Key;
		robo_control_flag.remote_off = 0;
		//MyRegister();
		Chassis_KEY_Ctrl();
		GIMBAL_KEY_Ctrl();
		temp = Shoot_Ready;
		Robo_Push_Massage_Cmd("Shoot_Mode", temp);
		if(keyboard.mouse_press_left.status == Press_Hold)
		{
			temp = Shoot_Fire;
			Robo_Push_Massage_Cmd("Shoot_Mode", temp);
		}
		else if(keyboard.mouse_press_left.status == Single_Clink)
		{
			temp = Shoot_Single_Shot;
			Robo_Push_Massage_Cmd("Shoot_Mode", temp);
		}
		// //Auto_Control();
		// // s2模式
		// switch (RC_Ctrl.rc.s2)
		// {
		// case RC_S_DOWM:
		// 	temp = Shoot_Off;
		// 	Robo_Push_Massage_Cmd("Shoot_Mode", temp);
		// 	break;
		// case RC_S_MID:
		// 	//Auto_Control();
		// 	temp = Shoot_Off;
		// 	Robo_Push_Massage_Cmd("Shoot_Mode", temp);
		// 	break;
		// case RC_S_UP:
			// 鼠标左键模式
		/*
			if(rc_ctrl.mouse.press_l)
			{
				temp = Shoot_Fire;
				robo_push_massage_cmd("shoot_mode", temp);
			}
			else
			{
				temp = Shoot_Ready;
				robo_push_massage_cmd("shoot_mode", temp);
			}*/
		// 	break;
		// default:
		// 	break;
		// }
		//鼠标右键模式
		if(RC_Ctrl.mouse.press_r)
		{
			flag = 1;
			Robo_Push_Massage_Cmd("Set_AA_on", flag);
		}
		else
		{
			Robo_Get_Massage_Cmd("Set_AA_on", temp);
			if(temp == 1)
			{
				Robo_Push_Massage_Cmd("Set_Gimbal_Yaw_Angle", AHRS.euler_angle.yaw);
				Robo_Push_Massage_Cmd("Set_Gimbal_Pitch_Angle", AHRS.euler_angle.pitch);
			}
			flag = 0;
			Robo_Push_Massage_Cmd("Set_AA_on", flag);
		}
		break;
	}
}
