#include "Robo_Chassis.h"
Task_Chassis_t chassis;

float Car_X;
float Car_Y;
float Car_W;
float FL;
float FR;
float BL;
float BR;
uint16_t power_limit, current_power;
float power_limit_percentage;
/**
 * @brief 将运动速度从云台坐标系转换为底盘坐标系
 * @param old_coordinate_velcoity 云台坐标系速度
 * @param expect_angle 期望角(云台角)
 * @param real_angle 实际角(底盘角)
 * @return 底盘坐标系结果
 */

Chassis_Velocity_t coordinate_conversion(Chassis_Velocity_t *old_coordinate_velcoity, float expect_angle, float real_angle);
/**
 * @brief 底盘任务初始化
 * 该函数执行底盘任务相关的初始化操作
 * @note 该函数定义为弱函数，可以依此为模板定义新的同名函数替换
 */
__weak void Chassis_Init(void)
{
	static Dji_Motor_t chassis_driver_motor[4];
	int16_t temp;
	// 底盘运动学解算初始化
	Chassis_Mechanical_Param_t mechanical_param;
	mechanical_param.wheel_base = 385;
	mechanical_param.wheel_track = 371;
	mechanical_param.wheel_radius = 76;
	mechanical_param.wheel_motor_reduction_ratio = 19;
	mechanical_param.rotation_direction = +1;
	Mecanum_Wheel_Kinematics_Init(&chassis.solve, mechanical_param);
	// 绑定底盘电机
	chassis.driver[CHASSIS_FL].motor = DJI_Motor_Init(&chassis_driver_motor[0], DJI_Motor_C620, 4, &can1);
	chassis.driver[CHASSIS_FR].motor = DJI_Motor_Init(&chassis_driver_motor[1], DJI_Motor_C620, 3, &can1);
	chassis.driver[CHASSIS_BL].motor = DJI_Motor_Init(&chassis_driver_motor[2], DJI_Motor_C620, 6, &can1);
	chassis.driver[CHASSIS_BR].motor = DJI_Motor_Init(&chassis_driver_motor[3], DJI_Motor_C620, 2, &can1);
	// PID初始化
	temp = Get_DJI_Motor_Control_Max(chassis_driver_motor);
	PID_Init(&chassis.driver[CHASSIS_FL].speed_PID, 15, 0.5f, 0, temp, -temp, 0.001f);
	PID_Init(&chassis.driver[CHASSIS_FR].speed_PID, 15, 0.5f, 0, temp, -temp, 0.001f);
	PID_Init(&chassis.driver[CHASSIS_BL].speed_PID, 15, 0.5f, 0, temp, -temp, 0.001f);
	PID_Init(&chassis.driver[CHASSIS_BR].speed_PID, 15, 0.5f, 0, temp, -temp, 0.001f);
	temp = PI;
	PID_Init(&chassis.yaw_follow_PID, 10, 0, 0, temp, -temp, 0.001f);
	
	power_limit = 0;
	current_power = 0;
	power_limit_percentage = 1.0f;
}
Reference_t* referee_point;
/**
 * @brief 底盘任务
 * @note 该函数定义为弱函数，可以依此为模板定义新的同名函数替换
 */
__weak void Chassis_Task(void *conifg)
{
	static float follow_yaw_angle, real_yaw_angle;
	Chassis_Velocity_t velcoity;
	float temp, temp2, temp_array[4];
	
	// 获取话题
	Robo_Get_Massage_Cmd("Set_Move_X_Speed", velcoity.vx);
	Robo_Get_Massage_Cmd("Set_Move_Y_Speed", velcoity.vy);
	Robo_Get_Massage_Cmd("Set_Chassis_Yaw_Angle", follow_yaw_angle);
	Robo_Get_Massage_Cmd("Real_Chassis_Yaw_Angle", real_yaw_angle);
	Robo_Get_Massage_Cmd("Chassis_Mode", chassis.mode);
	// 功率限制
	chassis.omni_wheel_chassis_power_limit.reference = *referee_point;
	power_limit = referee_point->game_robot_status.chassis_power_limit;
	//power_limit = 20.0f;
	current_power = referee_point->power_heat_data.chassis_power;
	Robo_Push_Massage_Cmd("Power Limit", power_limit);
	Robo_Push_Massage_Cmd("Current Power", current_power);

	uint16_t level = referee_point->game_robot_status.robot_level;
	uint16_t max_hp = referee_point->game_robot_status.maximum_HP;
	Robo_Push_Massage_Cmd("level", level);
	Robo_Push_Massage_Cmd("max_hp", max_hp);
	/*
	if (power_limit != 0)
	{
		if (current_power > power_limit-5)
			power_limit_percentage -= 0.05f;
		else
			power_limit_percentage += 0.05f;
	}
	if (power_limit_percentage > 1.0f)
		power_limit_percentage = 1.0f;
	velcoity.vx *= power_limit_percentage;
	velcoity.vy *= power_limit_percentage;
	*/
	
	// 处理数据到0~360
	follow_yaw_angle = follow_yaw_angle;
	real_yaw_angle = real_yaw_angle;
	// 将运动速度从云台坐标系转换为底盘坐标系
	velcoity.vw = 0;
	chassis.expect_speed = coordinate_conversion(&velcoity,follow_yaw_angle,real_yaw_angle);
	// 获取旋转方式
	//Robo_Get_Massage_Cmd("Spin", temp);
	if(RC_Ctrl.keyboard.key_Shift == 1)	//Spin Mode
	{
		chassis.expect_speed.vw = PI;
	}
	else	//Chassis Follow Yaw
	{
		temp = Zero_Crossing_Process(2 * PI, follow_yaw_angle, real_yaw_angle);
		chassis.expect_speed.vw = Basic_PID_Controller(&chassis.yaw_follow_PID, temp, real_yaw_angle);
	}
	/*
	switch (chassis.mode.rotate)
	{
	case Yaw_Follow_Mode:
		// 底盘跟随闭环
		temp = Zero_Crossing_Process(2 * PI, follow_yaw_angle, real_yaw_angle);
		chassis.expect_speed.vw = Basic_PID_Controller(&chassis.yaw_follow_PID, temp, real_yaw_angle);
		break;
	case Rotate_Made:
		chassis.expect_speed.vw = PI;// + rand() %1000 / 1000.0f * PI;
		break;
	case Chassis_Normal_Mode:
		break;
	}
	if(temp == 0)
	{
		// 底盘跟随闭环
		temp = Zero_Crossing_Process(2 * PI, follow_yaw_angle, real_yaw_angle);
		chassis.expect_speed.vw = Basic_PID_Controller(&chassis.yaw_follow_PID, temp, real_yaw_angle);
	}*/


	// 底盘运动学解算
	for (int i = 0; i < 4; i++)
		temp_array[i] = chassis.driver[i].motor->speed;
	Chassis_Inverse_Kinematics(&chassis.solve, &chassis.expect_speed, chassis.expect_driver_speed);
	Chassis_Forward_Kinematics(&chassis.solve, temp_array, &chassis.observation_speed);
	Robo_Push_Massage_Data("Chassis_Observation_Data", &chassis.observation_speed, sizeof(Chassis_Velocity_t));
	// 底盘速度环
	for (int i = 0; i < 4; i++)
	{
		if (robo_control_flag.remote_off == 0)
		{
			temp = Get_Motor_Speed_Data(chassis.driver[i].motor);
			chassis.driver[i].send_data = Basic_PID_Controller(&chassis.driver[i].speed_PID, chassis.expect_driver_speed[i], temp);
		}
		else
			chassis.driver[i].send_data = 0;
		Motor_Send_Data(chassis.driver[i].motor, chassis.driver[i].send_data);
	}
	
}
/**
 * @brief 将运动速度从云台坐标系转换为底盘坐标系
 * @param old_coordinate_velcoity 云台坐标系速度
 * @param expect_angle 期望角(云台角)
 * @param real_angle 实际角(底盘角)
 * @return 底盘坐标系结果
 */
static Chassis_Velocity_t coordinate_conversion(Chassis_Velocity_t *old_coordinate_velcoity, float expect_angle, float real_angle)
{
	float temp, temp1;
	Chassis_Velocity_t chassis_coordinate_velcoity;
	temp1 = -(Zero_Crossing_Process(2 * PI, expect_angle, real_angle) - real_angle);
	temp = old_coordinate_velcoity->vx * cos(temp1) - old_coordinate_velcoity->vy * sin(temp1);
	Car_X = temp;
	chassis_coordinate_velcoity.vy = old_coordinate_velcoity->vx * sin(temp1) + old_coordinate_velcoity->vy * cos(temp1);
	Car_Y = chassis_coordinate_velcoity.vy;
	chassis_coordinate_velcoity.vx = temp;
	chassis_coordinate_velcoity.vw = old_coordinate_velcoity->vw;
	return chassis_coordinate_velcoity;
}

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
