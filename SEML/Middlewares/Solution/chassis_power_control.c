#include "chassis_power_control.h"
#include <stdint.h>

int exceed_limit = 0;

uint8_t cap_state = 0;

typedef float fp32;
void power_control(Task_Chassis_t* chassis, float motor_send_data[4], float realtime_power)//chassis_move_t *power_control)
{

    uint16_t max_power_limit = 40;
    fp32 chassis_max_power = 0;
    float input_power = 0;		 // input power from battery (referee system)
    float initial_give_power[4]; // initial power from PID calculation
    float initial_total_power = 0;
    fp32 scaled_give_power[4];

    fp32 chassis_power = 0.0f;
    fp32 chassis_power_buffer = 0.0f;

    fp32 torque_coefficient = 1.99688994e-6f; // (20/16384)*(0.3)*(187/3591)/9.55
    fp32 a = 1.23e-07;						 // k1
    fp32 k2 = 1.453e-07;					 // k2
    fp32 constant = 4.081f;

    power_control_t power_control_hdlr;
    power_control_hdlr.max_power = chassis->referee.game_robot_status.chassis_power_limit;
    // power_control_hdlr.current_power = chassis->referee.power_heat_data.chassis_power;
    power_control_hdlr.current_power = realtime_power;
    power_control_hdlr.power_buffer = chassis->referee.power_heat_data.chassis_power_buffer;
    power_control_hdlr.buffer_pid = chassis->buffer_PID;

	chassis_power = power_control_hdlr.current_power;
	chassis_power_buffer = power_control_hdlr.power_buffer;
	float buffer_pid_out = Basic_PID_Controller(&(power_control_hdlr.buffer_pid), 50, chassis_power_buffer);
	max_power_limit = power_control_hdlr.max_power;
	input_power = max_power_limit - buffer_pid_out;
    chassis_max_power = input_power; // If supercap is offline, use input power directly

    // if (chassis->expect_speed.vw > 1 && chassis->expect_speed.vx * chassis->expect_speed.vx + chassis->expect_speed.vy * chassis->expect_speed.vy > 1)
    // {
    //     chassis_max_power *= 0.3; // If the robot is moving, the power is halved
    // }

    if (chassis_power_buffer < 1){
        for (int i = 0; i < 4; i++)
        {
            motor_send_data[i] = 0;
        }
        return;
    }

    for (int i = 0; i < 4; i++){
        power_control_hdlr.motor_speed[i] = chassis->expect_driver_speed[i];
        power_control_hdlr.motor_send_data[i] = chassis->driver[i].send_data;
    }

    for (uint8_t i = 0; i < 4; i++) // first get all the initial motor power and total motor power
    {
        initial_give_power[i] = power_control_hdlr.motor_send_data[i] * torque_coefficient * power_control_hdlr.motor_speed[i] +
                                k2 * power_control_hdlr.motor_speed[i] * power_control_hdlr.motor_speed[i] +
                                a * power_control_hdlr.motor_send_data[i] * power_control_hdlr.motor_send_data[i] + constant;

        if (initial_give_power < 0) // negative power not included (transitory)
            continue;
        initial_total_power += initial_give_power[i];
    }

    if (initial_total_power > chassis_max_power) // determine if larger than max power
    {
        fp32 power_scale = chassis_max_power / initial_total_power;
        for (uint8_t i = 0; i < 4; i++)
        {
            scaled_give_power[i] = initial_give_power[i] * power_scale; // get scaled power
            if (scaled_give_power[i] < 0)
            {
                continue;
            }

            fp32 b = torque_coefficient * power_control_hdlr.motor_speed[i];
            fp32 c = k2 * power_control_hdlr.motor_speed[i] * power_control_hdlr.motor_speed[i] - scaled_give_power[i] + constant;

            if (power_control_hdlr.motor_send_data[i] > 0) // Selection of the calculation formula according to the direction of the original moment
            {
                fp32 temp = (-b + sqrt(b * b - 4 * a * c)) / (2 * a);
                if (temp > 16000)
                {
                    power_control_hdlr.motor_send_data[i] = 16000;
                }
                else
                    power_control_hdlr.motor_send_data[i] = temp;
            }
            else
            {
                fp32 temp = (-b - sqrt(b * b - 4 * a * c)) / (2 * a);
                if (temp < -16000)
                {
                    power_control_hdlr.motor_send_data[i] = -16000;
                }
                else
                    power_control_hdlr.motor_send_data[i] = temp;
            }
        }
    }
    for (int i = 0; i < 4; i++)
    {
        motor_send_data[i] = power_control_hdlr.motor_send_data[i];
    }
}