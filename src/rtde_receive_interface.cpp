#include <ur_rtde/robot_state.h>
#include <ur_rtde/rtde.h>
#include <ur_rtde/rtde_receive_interface.h>
#include <ur_rtde/rtde_utility.h>
#include <ur_rtde/rtde_log_handler.h>
#include <ur_client_library/rtde/rtde_client.h>
#include <ur_client_library/rtde/rtde_package.h>
#include <ur_client_library/types.h>
#include <ur_client_library/rtde/data_package.h>
#include <ur_client_library/log.h>

#include <bitset>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <iomanip>
#include <memory>
#include <thread>
#include <fstream>
#include <mutex>
#include <variant>

using namespace urcl;

std::unordered_map<std::string, rtde_interface::DataPackage::_rtde_type_variant> g_type_list{
  // INPUTS
  { "speed_slider_mask", uint32_t() },
  { "speed_slider_fraction", double() },
  { "standard_digital_output_mask", uint8_t() },
  { "standard_digital_output", uint8_t() },
  { "configurable_digital_output_mask", uint8_t() },
  { "configurable_digital_output", uint8_t() },
  { "standard_analog_output_mask", uint8_t() },
  { "standard_analog_output_type", uint8_t() },
  { "standard_analog_output_0", double() },
  { "standard_analog_output_1", double() },
  { "external_force_torque", vector6d_t() },

  // INPUT / OUTPUT
  { "input_bit_registers0_to_31", uint32_t() },
  { "input_bit_registers32_to_63", uint32_t() },
  { "input_bit_register_64", bool() },
  { "input_bit_register_65", bool() },
  { "input_bit_register_66", bool() },
  { "input_bit_register_67", bool() },
  { "input_bit_register_68", bool() },
  { "input_bit_register_69", bool() },
  { "input_bit_register_70", bool() },
  { "input_bit_register_71", bool() },
  { "input_bit_register_72", bool() },
  { "input_bit_register_73", bool() },
  { "input_bit_register_74", bool() },
  { "input_bit_register_75", bool() },
  { "input_bit_register_76", bool() },
  { "input_bit_register_77", bool() },
  { "input_bit_register_78", bool() },
  { "input_bit_register_79", bool() },
  { "input_bit_register_80", bool() },
  { "input_bit_register_81", bool() },
  { "input_bit_register_82", bool() },
  { "input_bit_register_83", bool() },
  { "input_bit_register_84", bool() },
  { "input_bit_register_85", bool() },
  { "input_bit_register_86", bool() },
  { "input_bit_register_87", bool() },
  { "input_bit_register_88", bool() },
  { "input_bit_register_89", bool() },
  { "input_bit_register_90", bool() },
  { "input_bit_register_91", bool() },
  { "input_bit_register_92", bool() },
  { "input_bit_register_93", bool() },
  { "input_bit_register_94", bool() },
  { "input_bit_register_95", bool() },
  { "input_bit_register_96", bool() },
  { "input_bit_register_97", bool() },
  { "input_bit_register_98", bool() },
  { "input_bit_register_99", bool() },
  { "input_bit_register_100", bool() },
  { "input_bit_register_101", bool() },
  { "input_bit_register_102", bool() },
  { "input_bit_register_103", bool() },
  { "input_bit_register_104", bool() },
  { "input_bit_register_105", bool() },
  { "input_bit_register_106", bool() },
  { "input_bit_register_107", bool() },
  { "input_bit_register_108", bool() },
  { "input_bit_register_109", bool() },
  { "input_bit_register_110", bool() },
  { "input_bit_register_111", bool() },
  { "input_bit_register_112", bool() },
  { "input_bit_register_113", bool() },
  { "input_bit_register_114", bool() },
  { "input_bit_register_115", bool() },
  { "input_bit_register_116", bool() },
  { "input_bit_register_117", bool() },
  { "input_bit_register_118", bool() },
  { "input_bit_register_119", bool() },
  { "input_bit_register_120", bool() },
  { "input_bit_register_121", bool() },
  { "input_bit_register_122", bool() },
  { "input_bit_register_123", bool() },
  { "input_bit_register_124", bool() },
  { "input_bit_register_125", bool() },
  { "input_bit_register_126", bool() },
  { "input_bit_register_127", bool() },
  { "input_int_register_0", int32_t() },
  { "input_int_register_1", int32_t() },
  { "input_int_register_2", int32_t() },
  { "input_int_register_3", int32_t() },
  { "input_int_register_4", int32_t() },
  { "input_int_register_5", int32_t() },
  { "input_int_register_6", int32_t() },
  { "input_int_register_7", int32_t() },
  { "input_int_register_8", int32_t() },
  { "input_int_register_9", int32_t() },
  { "input_int_register_10", int32_t() },
  { "input_int_register_11", int32_t() },
  { "input_int_register_12", int32_t() },
  { "input_int_register_13", int32_t() },
  { "input_int_register_14", int32_t() },
  { "input_int_register_15", int32_t() },
  { "input_int_register_16", int32_t() },
  { "input_int_register_17", int32_t() },
  { "input_int_register_18", int32_t() },
  { "input_int_register_19", int32_t() },
  { "input_int_register_20", int32_t() },
  { "input_int_register_21", int32_t() },
  { "input_int_register_22", int32_t() },
  { "input_int_register_23", int32_t() },
  { "input_int_register_24", int32_t() },
  { "input_int_register_25", int32_t() },
  { "input_int_register_26", int32_t() },
  { "input_int_register_27", int32_t() },
  { "input_int_register_28", int32_t() },
  { "input_int_register_29", int32_t() },
  { "input_int_register_30", int32_t() },
  { "input_int_register_31", int32_t() },
  { "input_int_register_32", int32_t() },
  { "input_int_register_33", int32_t() },
  { "input_int_register_34", int32_t() },
  { "input_int_register_35", int32_t() },
  { "input_int_register_36", int32_t() },
  { "input_int_register_37", int32_t() },
  { "input_int_register_38", int32_t() },
  { "input_int_register_39", int32_t() },
  { "input_int_register_40", int32_t() },
  { "input_int_register_41", int32_t() },
  { "input_int_register_42", int32_t() },
  { "input_int_register_43", int32_t() },
  { "input_int_register_44", int32_t() },
  { "input_int_register_45", int32_t() },
  { "input_int_register_46", int32_t() },
  { "input_int_register_47", int32_t() },
  { "input_double_register_0", double() },
  { "input_double_register_1", double() },
  { "input_double_register_2", double() },
  { "input_double_register_3", double() },
  { "input_double_register_4", double() },
  { "input_double_register_5", double() },
  { "input_double_register_6", double() },
  { "input_double_register_7", double() },
  { "input_double_register_8", double() },
  { "input_double_register_9", double() },
  { "input_double_register_10", double() },
  { "input_double_register_11", double() },
  { "input_double_register_12", double() },
  { "input_double_register_13", double() },
  { "input_double_register_14", double() },
  { "input_double_register_15", double() },
  { "input_double_register_16", double() },
  { "input_double_register_17", double() },
  { "input_double_register_18", double() },
  { "input_double_register_19", double() },
  { "input_double_register_20", double() },
  { "input_double_register_21", double() },
  { "input_double_register_22", double() },
  { "input_double_register_23", double() },
  { "input_double_register_24", double() },
  { "input_double_register_25", double() },
  { "input_double_register_26", double() },
  { "input_double_register_27", double() },
  { "input_double_register_28", double() },
  { "input_double_register_29", double() },
  { "input_double_register_30", double() },
  { "input_double_register_31", double() },
  { "input_double_register_32", double() },
  { "input_double_register_33", double() },
  { "input_double_register_34", double() },
  { "input_double_register_35", double() },
  { "input_double_register_36", double() },
  { "input_double_register_37", double() },
  { "input_double_register_38", double() },
  { "input_double_register_39", double() },
  { "input_double_register_40", double() },
  { "input_double_register_41", double() },
  { "input_double_register_42", double() },
  { "input_double_register_43", double() },
  { "input_double_register_44", double() },
  { "input_double_register_45", double() },
  { "input_double_register_46", double() },
  { "input_double_register_47", double() },

  // OUTPUTS
  { "timestamp", double() },
  { "target_q", vector6d_t() },
  { "target_qd", vector6d_t() },
  { "target_qdd", vector6d_t() },
  { "target_current", vector6d_t() },
  { "target_moment", vector6d_t() },
  { "actual_q", vector6d_t() },
  { "actual_qd", vector6d_t() },
  { "actual_current", vector6d_t() },
  { "actual_current_window", vector6d_t() },
  { "actual_current_as_torque", vector6d_t() },
  { "joint_control_output", vector6d_t() },
  { "actual_TCP_pose", vector6d_t() },
  { "actual_TCP_speed", vector6d_t() },
  { "actual_TCP_force", vector6d_t() },
  { "target_TCP_pose", vector6d_t() },
  { "target_TCP_speed", vector6d_t() },
  { "tcp_offset", vector6d_t() },
  { "actual_TCP_acceleration", vector6d_t() },
  { "target_TCP_acceleration", vector6d_t() },
  { "actual_digital_input_bits", uint64_t() },
  { "actual_configurable_digital_input_bits", uint64_t() },
  { "joint_temperatures", vector6d_t() },
  { "actual_execution_time", double() },
  { "target_execution_time", double() },
  { "robot_mode", int32_t() },
  { "joint_mode", vector6int32_t() },
  { "safety_mode", int32_t() },
  { "safety_status", int32_t() },
  { "actual_tool_accelerometer", vector3d_t() },
  { "speed_scaling", double() },
  { "target_speed_fraction", double() },
  { "actual_momentum", double() },
  { "actual_main_voltage", double() },
  { "actual_robot_voltage", double() },
  { "actual_robot_current", double() },
  { "actual_joint_voltage", vector6d_t() },
  { "actual_digital_output_bits", uint64_t() },
  { "actual_configurable_digital_output_bits", uint64_t() },
  { "runtime_state", uint32_t() },
  { "elbow_position", vector3d_t() },
  { "elbow_velocity", vector3d_t() },
  { "robot_status_bits", uint32_t() },
  { "safety_status_bits", uint32_t() },
  { "analog_io_types", uint32_t() },
  { "standard_analog_input0", double() },
  { "standard_analog_input1", double() },
  { "standard_analog_output0", double() },
  { "standard_analog_output1", double() },
  { "io_current", double() },
  { "output_bit_registers0_to_31", uint32_t() },
  { "output_bit_registers32_to_63", uint32_t() },
  { "output_bit_register_64", bool() },
  { "output_bit_register_65", bool() },
  { "output_bit_register_66", bool() },
  { "output_bit_register_67", bool() },
  { "output_bit_register_68", bool() },
  { "output_bit_register_69", bool() },
  { "output_bit_register_70", bool() },
  { "output_bit_register_71", bool() },
  { "output_bit_register_72", bool() },
  { "output_bit_register_73", bool() },
  { "output_bit_register_74", bool() },
  { "output_bit_register_75", bool() },
  { "output_bit_register_76", bool() },
  { "output_bit_register_77", bool() },
  { "output_bit_register_78", bool() },
  { "output_bit_register_79", bool() },
  { "output_bit_register_80", bool() },
  { "output_bit_register_81", bool() },
  { "output_bit_register_82", bool() },
  { "output_bit_register_83", bool() },
  { "output_bit_register_84", bool() },
  { "output_bit_register_85", bool() },
  { "output_bit_register_86", bool() },
  { "output_bit_register_87", bool() },
  { "output_bit_register_88", bool() },
  { "output_bit_register_89", bool() },
  { "output_bit_register_90", bool() },
  { "output_bit_register_91", bool() },
  { "output_bit_register_92", bool() },
  { "output_bit_register_93", bool() },
  { "output_bit_register_94", bool() },
  { "output_bit_register_95", bool() },
  { "output_bit_register_96", bool() },
  { "output_bit_register_97", bool() },
  { "output_bit_register_98", bool() },
  { "output_bit_register_99", bool() },
  { "output_bit_register_100", bool() },
  { "output_bit_register_101", bool() },
  { "output_bit_register_102", bool() },
  { "output_bit_register_103", bool() },
  { "output_bit_register_104", bool() },
  { "output_bit_register_105", bool() },
  { "output_bit_register_106", bool() },
  { "output_bit_register_107", bool() },
  { "output_bit_register_108", bool() },
  { "output_bit_register_109", bool() },
  { "output_bit_register_110", bool() },
  { "output_bit_register_111", bool() },
  { "output_bit_register_112", bool() },
  { "output_bit_register_113", bool() },
  { "output_bit_register_114", bool() },
  { "output_bit_register_115", bool() },
  { "output_bit_register_116", bool() },
  { "output_bit_register_117", bool() },
  { "output_bit_register_118", bool() },
  { "output_bit_register_119", bool() },
  { "output_bit_register_120", bool() },
  { "output_bit_register_121", bool() },
  { "output_bit_register_122", bool() },
  { "output_bit_register_123", bool() },
  { "output_bit_register_124", bool() },
  { "output_bit_register_125", bool() },
  { "output_bit_register_126", bool() },
  { "output_bit_register_127", bool() },
  { "output_int_register_0", int32_t() },
  { "output_int_register_1", int32_t() },
  { "output_int_register_2", int32_t() },
  { "output_int_register_3", int32_t() },
  { "output_int_register_4", int32_t() },
  { "output_int_register_5", int32_t() },
  { "output_int_register_6", int32_t() },
  { "output_int_register_7", int32_t() },
  { "output_int_register_8", int32_t() },
  { "output_int_register_9", int32_t() },
  { "output_int_register_10", int32_t() },
  { "output_int_register_11", int32_t() },
  { "output_int_register_12", int32_t() },
  { "output_int_register_13", int32_t() },
  { "output_int_register_14", int32_t() },
  { "output_int_register_15", int32_t() },
  { "output_int_register_16", int32_t() },
  { "output_int_register_17", int32_t() },
  { "output_int_register_18", int32_t() },
  { "output_int_register_19", int32_t() },
  { "output_int_register_20", int32_t() },
  { "output_int_register_21", int32_t() },
  { "output_int_register_22", int32_t() },
  { "output_int_register_23", int32_t() },
  { "output_int_register_24", int32_t() },
  { "output_int_register_25", int32_t() },
  { "output_int_register_26", int32_t() },
  { "output_int_register_27", int32_t() },
  { "output_int_register_28", int32_t() },
  { "output_int_register_29", int32_t() },
  { "output_int_register_30", int32_t() },
  { "output_int_register_31", int32_t() },
  { "output_int_register_32", int32_t() },
  { "output_int_register_33", int32_t() },
  { "output_int_register_34", int32_t() },
  { "output_int_register_35", int32_t() },
  { "output_int_register_36", int32_t() },
  { "output_int_register_37", int32_t() },
  { "output_int_register_38", int32_t() },
  { "output_int_register_39", int32_t() },
  { "output_int_register_40", int32_t() },
  { "output_int_register_41", int32_t() },
  { "output_int_register_42", int32_t() },
  { "output_int_register_43", int32_t() },
  { "output_int_register_44", int32_t() },
  { "output_int_register_45", int32_t() },
  { "output_int_register_46", int32_t() },
  { "output_int_register_47", int32_t() },
  { "output_double_register_0", double() },
  { "output_double_register_1", double() },
  { "output_double_register_2", double() },
  { "output_double_register_3", double() },
  { "output_double_register_4", double() },
  { "output_double_register_5", double() },
  { "output_double_register_6", double() },
  { "output_double_register_7", double() },
  { "output_double_register_8", double() },
  { "output_double_register_9", double() },
  { "output_double_register_10", double() },
  { "output_double_register_11", double() },
  { "output_double_register_12", double() },
  { "output_double_register_13", double() },
  { "output_double_register_14", double() },
  { "output_double_register_15", double() },
  { "output_double_register_16", double() },
  { "output_double_register_17", double() },
  { "output_double_register_18", double() },
  { "output_double_register_19", double() },
  { "output_double_register_20", double() },
  { "output_double_register_21", double() },
  { "output_double_register_22", double() },
  { "output_double_register_23", double() },
  { "output_double_register_24", double() },
  { "output_double_register_25", double() },
  { "output_double_register_26", double() },
  { "output_double_register_27", double() },
  { "output_double_register_28", double() },
  { "output_double_register_29", double() },
  { "output_double_register_30", double() },
  { "output_double_register_31", double() },
  { "output_double_register_32", double() },
  { "output_double_register_33", double() },
  { "output_double_register_34", double() },
  { "output_double_register_35", double() },
  { "output_double_register_36", double() },
  { "output_double_register_37", double() },
  { "output_double_register_38", double() },
  { "output_double_register_39", double() },
  { "output_double_register_40", double() },
  { "output_double_register_41", double() },
  { "output_double_register_42", double() },
  { "output_double_register_43", double() },
  { "output_double_register_44", double() },
  { "output_double_register_45", double() },
  { "output_double_register_46", double() },
  { "output_double_register_47", double() },
  { "actual_robot_energy_consumed", double() },
  { "actual_robot_braking_energy_dissipated", double() },
  { "encoder0_raw", int32_t() },
  { "encoder1_raw", int32_t() },
  { "euromap67_input_bits", uint32_t() },
  { "euromap67_output_bits", uint32_t() },
  { "euromap67_24V_voltage", double() },
  { "euromap67_24V_current", double() },
  { "tool_mode", uint32_t() },
  { "tool_analog_input_types", uint32_t() },
  { "tool_analog_input0", double() },
  { "tool_analog_input1", double() },
  { "tool_output_voltage", int32_t() },
  { "tool_output_current", double() },
  { "tool_temperature", double() },
  { "tool_output_mode", uint8_t() },
  { "tool_digital_output0_mode", uint8_t() },
  { "tool_digital_output1_mode", uint8_t() },
  { "tcp_force_scalar", double() },
  { "joint_position_deviation_ratio", double() },
  { "collision_detection_ratio", double() },
  { "ft_raw_wrench", vector6d_t() },
  { "wrench_calc_from_currents", vector6d_t() },
  { "payload", double() },
  { "payload_cog", vector3d_t() },
  { "payload_inertia", vector6d_t() },
  { "script_control_line", uint32_t() },
  { "time_scale_source", int32_t() },

  // NOT IN OFFICIAL DOCS
  { "tool_digital_output_mask", uint8_t() },
  { "tool_digital_output", uint8_t() },
};

namespace ur_rtde
{
RTDEReceiveInterface::RTDEReceiveInterface(std::string hostname, double frequency, std::vector<std::string> variables,
                                           bool verbose, bool use_upper_range_registers, int rt_priority)
    : hostname_(std::move(hostname)),
      frequency_(frequency),
      variables_(std::move(variables)),
      verbose_(verbose),
      use_upper_range_registers_(use_upper_range_registers),
      rt_priority_(rt_priority)
{
  std::unique_ptr<RTDELogHandler> log_handler(new RTDELogHandler);
  urcl::registerLogHandler(std::move(log_handler));
  urcl::setLogLevel(urcl::LogLevel::INFO);

  // Check if realtime kernel is available and set realtime priority for the interface.
  if (RTDEUtility::isRealtimeKernelAvailable())
  {
    if (!RTDEUtility::setRealtimePriority(rt_priority_))
    {
      URCL_LOG_WARN("Failed to set realtime priority even though a realtime kernel is available!");
    }
    else
    {
      if (verbose_)
      {
        URCL_LOG_INFO("Realtime priority set successfully!");
      }
    }
  }
  else
  {
    if (verbose_)
    {
      URCL_LOG_INFO("Realtime kernel not found, consider using a realtime kernel for better "
                   "performance (not required).");
    }
  }

  if (use_upper_range_registers_)
    register_offset_ = 24;
  else
    register_offset_ = 0;

  // Setup output recipes
  setupRecipes();
  // Note that the input recipes are empty for the receive interface.
  std::vector<std::string> input_recipes = {};

  rtde_ = std::make_shared<urcl::rtde_interface::RTDEClient>(hostname_, notifier_, variables_, input_recipes, frequency_);
  const unsigned long max_connection_attempts = 3;
  const std::chrono::milliseconds reconnection_timeout(2000);
  //urcl::setLogLevel(urcl::LogLevel::ERROR);
  rtde_->init(max_connection_attempts, reconnection_timeout);

  // Set delta time to be used by recordCallback
  delta_time_ = 1 / frequency_;

  // Init pausing state
  pausing_state_ = PausingState::RUNNING;
  pausing_ramp_up_increment_ = 0.01;

  // Start RTDE data synchronization
  rtde_->start();
  urcl::setLogLevel(urcl::LogLevel::INFO);
  std::unique_ptr<urcl::rtde_interface::DataPackage> data_pkg = rtde_->getDataPackage(READ_TIMEOUT);
  if (data_pkg)
  {
    robot_data_ = std::move(data_pkg);
  }

  // Start executing receiveCallback
  th_.start(std::bind(&RTDEReceiveInterface::receiveCallback, this, std::placeholders::_1));
}

RTDEReceiveInterface::~RTDEReceiveInterface()
{
  // Stop the receive callback function
  th_.stop();
}

bool RTDEReceiveInterface::setupRecipes()
{
  if (variables_.empty())
  {
    // Assume all variables
    variables_ = {"timestamp",
                  "target_q",
                  "target_qd",
                  "target_qdd",
                  "target_current",
                  "target_moment",
                  "actual_q",
                  "actual_qd",
                  "actual_current",
                  "actual_current_as_torque",
                  "joint_control_output",
                  "actual_TCP_pose",
                  "actual_TCP_speed",
                  "actual_TCP_force",
                  "target_TCP_pose",
                  "target_TCP_speed",
                  "actual_digital_input_bits",
                  "joint_temperatures",
                  "actual_execution_time",
                  "robot_mode",
                  "joint_mode",
                  "safety_mode",
                  "actual_tool_accelerometer",
                  "speed_scaling",
                  "target_speed_fraction",
                  "actual_momentum",
                  "actual_main_voltage",
                  "actual_robot_voltage",
                  "actual_robot_current",
                  "actual_joint_voltage",
                  "actual_digital_output_bits",
                  "runtime_state",
                  "standard_analog_input0",
                  "standard_analog_input1",
                  "standard_analog_output0",
                  "standard_analog_output1",
                  "robot_status_bits",
                  "safety_status_bits",
                  "ft_raw_wrench",
                  "payload",
                  "payload_cog",
                  "payload_inertia"
    };

    if (use_upper_range_registers_)
    {
      variables_.emplace_back(outIntReg(2));
      for (int i = 12; i <= 19; i++)
        variables_.emplace_back(outIntReg(i));
      for (int i = 12; i <= 19; i++)
        variables_.emplace_back(outDoubleReg(i));
    }
    else
    {
      variables_.emplace_back(outIntReg(2));
      for (int i = 12; i <= 19; i++)
        variables_.emplace_back(outIntReg(i));
      for (int i = 12; i <= 19; i++)
        variables_.emplace_back(outDoubleReg(i));
    }
  }
  return true;
}

void RTDEReceiveInterface::receiveCallback(std::atomic<bool> *stop_thread)
{
  while (!*stop_thread)
  {
    // Read latest RTDE package. This will block for READ_TIMEOUT, so the
    // robot will effectively be in charge of setting the frequency of this loop unless RTDE
    // communication doesn't work in which case the user will be notified.

    std::unique_ptr<urcl::rtde_interface::DataPackage> data_pkg = rtde_->getDataPackage(READ_TIMEOUT);
    if (data_pkg)
    {
      robot_data_mutex_.lock();
      robot_data_ = std::move(data_pkg);
      robot_data_mutex_.unlock();
    }
    else
    {
      // The client isn't connected properly anymore / doesn't receive any data anymore. Stop the
      // program.
      std::cerr << "Could not get fresh data package from robot" << std::endl;
      th_.signalStop();
      record_thrd_.signalStop();
    }
  }
}

template <typename T>
void RTDEReceiveInterface::readData(const std::shared_ptr<urcl::rtde_interface::DataPackage>& robot_data,
                                           const std::string& var_name, T& data)
{
  std::scoped_lock lock(robot_data_mutex_);
  if (!robot_data->getData(var_name, data))
  {
    // This throwing should never happen unless misconfigured
    std::string error_msg = "Did not find '" + var_name + "' in data sent from robot. This should not happen!";
    throw std::runtime_error(error_msg);
  }
}

std::chrono::steady_clock::time_point RTDEReceiveInterface::initPeriod()
{
  return std::chrono::steady_clock::now();
}

void RTDEReceiveInterface::waitPeriod(const std::chrono::steady_clock::time_point &t_cycle_start)
{
  RTDEUtility::waitPeriod(t_cycle_start, delta_time_);
}

bool RTDEReceiveInterface::startFileRecording(const std::string &filename, const std::vector<std::string> &variables)
{
  // Init file recording
  file_recording_ = std::make_shared<std::ofstream>(filename);
  *file_recording_ << std::fixed << std::setprecision(6);

  // Write header

  if (!variables.empty())
  {
      record_variables_ = variables;
  }
  else
  {
      record_variables_ = variables_;
  }

  for (size_t i=0; i < record_variables_.size() ; i++)
  {
    rtde_interface::DataPackage::_rtde_type_variant entry = g_type_list[record_variables_[i]];
    uint16_t entry_size = 0;
    if (std::holds_alternative<bool>(entry))
      entry_size = 1;
    else if (std::holds_alternative<uint8_t>(entry))
      entry_size = 1;
    else if (std::holds_alternative<uint32_t>(entry))
      entry_size = 1;
    else if (std::holds_alternative<uint64_t>(entry))
      entry_size = 1;
    else if (std::holds_alternative<int32_t>(entry))
      entry_size = 1;
    else if (std::holds_alternative<double>(entry))
      entry_size = 1;
    else if (std::holds_alternative<vector3d_t>(entry))
      entry_size = 3;
    else if (std::holds_alternative<vector6d_t>(entry))
      entry_size = 6;
    else if (std::holds_alternative<vector6int32_t>(entry))
      entry_size = 6;
    else if (std::holds_alternative<vector6uint32_t>(entry))
      entry_size = 6;

    if (entry_size > 1)
    {
      for (int j = 0; j < entry_size; j++)
      {
        *file_recording_ << record_variables_[i] + '_' + std::to_string(j);
        if (i != record_variables_.size() - 1)  // No comma at the end of line
        *file_recording_ << ",";
        else
        {
        if (j != entry_size - 1)
            *file_recording_ << ",";
        }
      }
    }
    else
    {
      *file_recording_ << record_variables_[i];
      if (i != record_variables_.size() - 1)  // No comma at the end of line
          *file_recording_ << ",";
    }
  }

  // End the header line
  *file_recording_ << std::endl;

  // Start recorder thread
  record_thrd_.start(std::bind(&RTDEReceiveInterface::recordCallback, this, std::placeholders::_1));
  return true;
}

bool RTDEReceiveInterface::stopFileRecording()
{
  record_thrd_.stop();

  // Close the file
  if (file_recording_ != nullptr)
    file_recording_->close();

  return true;
}

void RTDEReceiveInterface::recordCallback(std::atomic<bool> *stop_thread)
{
  while (!*stop_thread)
  {
    auto t_start = std::chrono::steady_clock::now();
    for (size_t i=0; i < record_variables_.size(); i++)
    {
      rtde_interface::DataPackage::_rtde_type_variant entry = g_type_list[record_variables_[i]];
      std::string entry_str = "";
      if (std::holds_alternative<bool>(entry))
      {
        bool entry_data;
        readData(robot_data_, record_variables_[i], entry_data);
        entry_str = std::to_string(entry_data);
        *file_recording_ << entry_str;
      }
      else if (std::holds_alternative<uint8_t>(entry))
      {
        uint8_t entry_data;
        readData(robot_data_, record_variables_[i], entry_data);
        entry_str = std::to_string(entry_data);
        *file_recording_ << entry_str;
      }
      else if (std::holds_alternative<uint32_t>(entry))
      {
        uint32_t entry_data;
        readData(robot_data_, record_variables_[i], entry_data);
        entry_str = std::to_string(entry_data);
        *file_recording_ << entry_str;
      }
      else if (std::holds_alternative<uint64_t>(entry))
      {
        uint64_t entry_data;
        readData(robot_data_, record_variables_[i], entry_data);
        entry_str = std::to_string(entry_data);
        *file_recording_ << entry_str;
      }
      else if (std::holds_alternative<int32_t>(entry))
      {
        int32_t entry_data;
        readData(robot_data_, record_variables_[i], entry_data);
        entry_str = std::to_string(entry_data);
        *file_recording_ << entry_str;
      }
      else if (std::holds_alternative<double>(entry))
      {
        double entry_data;
        readData(robot_data_, record_variables_[i], entry_data);
        entry_str = std::to_string(entry_data);
        *file_recording_ << entry_str;
      }
      else if (std::holds_alternative<vector3d_t>(entry))
      {
        vector3d_t entry_data;
        readData(robot_data_, record_variables_[i], entry_data);
        for (size_t j=0; j< entry_data.size(); j++)
        {
          entry_str = std::to_string(entry_data[j]);
          *file_recording_ << entry_str;
          if (j != entry_data.size() - 1)  // No comma at the end of line
            *file_recording_ << ",";
        }
      }
      else if (std::holds_alternative<vector6d_t>(entry))
      {
        vector6d_t entry_data;
        readData(robot_data_, record_variables_[i], entry_data);
        for (size_t j=0; j< entry_data.size(); j++)
        {
          entry_str = std::to_string(entry_data[j]);
          *file_recording_ << entry_str;
          if (j != entry_data.size() - 1)  // No comma at the end of line
            *file_recording_ << ",";
        }
      }
      else if (std::holds_alternative<vector6int32_t>(entry))
      {
        vector6int32_t entry_data;
        readData(robot_data_, record_variables_[i], entry_data);
        for (size_t j=0; j< entry_data.size(); j++)
        {
          entry_str = std::to_string(entry_data[j]);
          *file_recording_ << entry_str;
          if (j != entry_data.size() - 1)  // No comma at the end of line
            *file_recording_ << ",";
        }
      }
      else if (std::holds_alternative<vector6uint32_t>(entry))
      {
        vector6uint32_t entry_data;
        readData(robot_data_, record_variables_[i], entry_data);
        for (size_t j=0; j< entry_data.size(); j++)
        {
          entry_str = std::to_string(entry_data[j]);
          *file_recording_ << entry_str;
          if (j != entry_data.size() - 1)  // No comma at the end of line
            *file_recording_ << ",";
        }
      }
      if (i != record_variables_.size() - 1)  // No comma at the end of line
        *file_recording_ << ",";
    }
    *file_recording_ << std::endl;  // End row
    waitPeriod(t_start);
    }
}

double RTDEReceiveInterface::getTimestamp()
{
  double timestamp;
  readData(robot_data_, "timestamp", timestamp);
  return timestamp;
}

std::vector<double> RTDEReceiveInterface::getTargetQ()
{
  vector6d_t target_q;
  readData(robot_data_, "target_q", target_q);
  return RTDEUtility::array_to_vector(target_q);
}

std::vector<double> RTDEReceiveInterface::getTargetQd()
{
  vector6d_t target_qd;
  readData(robot_data_, "target_qd", target_qd);
  return RTDEUtility::array_to_vector(target_qd);
}

std::vector<double> RTDEReceiveInterface::getTargetQdd()
{
  vector6d_t target_qdd;
  readData(robot_data_, "target_qdd", target_qdd);
  return RTDEUtility::array_to_vector(target_qdd);
}

std::vector<double> RTDEReceiveInterface::getTargetCurrent()
{
  vector6d_t target_current;
  readData(robot_data_, "target_current", target_current);
  return RTDEUtility::array_to_vector(target_current);
}

std::vector<double> RTDEReceiveInterface::getTargetMoment()
{
  vector6d_t target_moment;
  readData(robot_data_, "target_moment", target_moment);
  return RTDEUtility::array_to_vector(target_moment);
}

std::vector<double> RTDEReceiveInterface::getActualQ()
{
  vector6d_t actual_q;
  readData(robot_data_, "actual_q", actual_q);
  return RTDEUtility::array_to_vector(actual_q);
}

std::vector<double> RTDEReceiveInterface::getActualQd()
{
  vector6d_t actual_qd;
  readData(robot_data_, "actual_qd", actual_qd);
  return RTDEUtility::array_to_vector(actual_qd);
}

std::vector<double> RTDEReceiveInterface::getActualCurrent()
{
  vector6d_t actual_current;
  readData(robot_data_, "actual_current", actual_current);
  return RTDEUtility::array_to_vector(actual_current);
}

std::vector<double> RTDEReceiveInterface::getJointControlOutput()
{
  vector6d_t joint_control_output;
  readData(robot_data_, "joint_control_output", joint_control_output);
  return RTDEUtility::array_to_vector(joint_control_output);
}

std::vector<double> RTDEReceiveInterface::getActualTCPPose()
{
  vector6d_t actual_tcp_pose;
  readData(robot_data_, "actual_TCP_pose", actual_tcp_pose);
  return RTDEUtility::array_to_vector(actual_tcp_pose);
}

std::vector<double> RTDEReceiveInterface::getActualTCPSpeed()
{
  vector6d_t actual_tcp_speed;
  readData(robot_data_, "actual_TCP_speed", actual_tcp_speed);
  return RTDEUtility::array_to_vector(actual_tcp_speed);
}

std::vector<double> RTDEReceiveInterface::getActualTCPForce()
{
  vector6d_t actual_tcp_force;
  readData(robot_data_, "actual_TCP_force", actual_tcp_force);
  return RTDEUtility::array_to_vector(actual_tcp_force);
}

std::vector<double> RTDEReceiveInterface::getTargetTCPPose()
{
  vector6d_t target_tcp_pose;
  readData(robot_data_, "target_TCP_pose", target_tcp_pose);
  return RTDEUtility::array_to_vector(target_tcp_pose);
}

std::vector<double> RTDEReceiveInterface::getTargetTCPSpeed()
{
  vector6d_t target_tcp_speed;
  readData(robot_data_, "target_TCP_speed", target_tcp_speed);
  return RTDEUtility::array_to_vector(target_tcp_speed);
}

uint64_t RTDEReceiveInterface::getActualDigitalInputBits()
{
  uint64_t actual_digital_input_bits;
  readData(robot_data_, "actual_digital_input_bits", actual_digital_input_bits);
  return actual_digital_input_bits;
}

bool RTDEReceiveInterface::getDigitalInState(std::uint8_t input_id)
{
  uint64_t input_bits = getActualDigitalInputBits();
  std::bitset<std::numeric_limits<uint64_t>::digits> input_bitset(input_bits);
  return input_bitset.test(input_id);
}

std::vector<double> RTDEReceiveInterface::getJointTemperatures()
{
  vector6d_t joint_temperatures;
  readData(robot_data_, "joint_temperatures", joint_temperatures);
  return RTDEUtility::array_to_vector(joint_temperatures);
}

double RTDEReceiveInterface::getActualExecutionTime()
{
  double actual_execution_time;
  readData(robot_data_, "actual_execution_time", actual_execution_time);
  return actual_execution_time;
}

int32_t RTDEReceiveInterface::getRobotMode()
{
  int32_t robot_mode;
  readData(robot_data_, "robot_mode", robot_mode);
  return robot_mode;
}

uint32_t RTDEReceiveInterface::getRobotStatus()
{
  uint32_t robot_status;
  readData(robot_data_, "robot_status_bits", robot_status);
  return robot_status;
}

std::vector<int32_t> RTDEReceiveInterface::getJointMode()
{
  vector6int32_t joint_mode;
  readData(robot_data_, "joint_mode", joint_mode);
  return RTDEUtility::array_to_vector(joint_mode);
}

int32_t RTDEReceiveInterface::getSafetyMode()
{
  int32_t safety_mode;
  readData(robot_data_, "safety_mode", safety_mode);
  return safety_mode;
}

uint32_t RTDEReceiveInterface::getSafetyStatusBits()
{
  uint32_t safety_status_bits;
  readData(robot_data_, "safety_status_bits", safety_status_bits);
  return safety_status_bits;
}

std::vector<double> RTDEReceiveInterface::getActualToolAccelerometer()
{
  vector3d_t actual_tool_accelerometer;
  readData(robot_data_, "actual_tool_accelerometer", actual_tool_accelerometer);
  return RTDEUtility::array_to_vector(actual_tool_accelerometer);
}

double RTDEReceiveInterface::getSpeedScaling()
{
  double speed_scaling;
  readData(robot_data_, "speed_scaling", speed_scaling);
  return speed_scaling;
}

double RTDEReceiveInterface::getTargetSpeedFraction()
{
  double target_speed_fraction;
  readData(robot_data_, "target_speed_fraction", target_speed_fraction);
  return target_speed_fraction;
}

double RTDEReceiveInterface::getActualMomentum()
{
  double actual_momentum;
  readData(robot_data_, "actual_momentum", actual_momentum);
  return actual_momentum;
}

double RTDEReceiveInterface::getActualMainVoltage()
{
  double actual_main_voltage;
  readData(robot_data_, "actual_main_voltage", actual_main_voltage);
  return actual_main_voltage;
}

double RTDEReceiveInterface::getActualRobotVoltage()
{
  double actual_robot_voltage;
  readData(robot_data_, "actual_robot_voltage", actual_robot_voltage);
  return actual_robot_voltage;
}

double RTDEReceiveInterface::getActualRobotCurrent()
{
  double actual_robot_current;
  readData(robot_data_, "actual_robot_current", actual_robot_current);
  return actual_robot_current;
}

std::vector<double> RTDEReceiveInterface::getActualJointVoltage()
{
  vector6d_t actual_joint_voltage;
  readData(robot_data_, "actual_joint_voltage", actual_joint_voltage);
  return RTDEUtility::array_to_vector(actual_joint_voltage);
}

uint64_t RTDEReceiveInterface::getActualDigitalOutputBits()
{
  uint64_t actual_digital_output_bits;
  readData(robot_data_, "actual_digital_output_bits", actual_digital_output_bits);
  return actual_digital_output_bits;
}

bool RTDEReceiveInterface::getDigitalOutState(std::uint8_t output_id)
{
  uint64_t output_bits = getActualDigitalOutputBits();
  std::bitset<std::numeric_limits<uint64_t>::digits> output_bitset(output_bits);
  return output_bitset.test(output_id);
}

uint32_t RTDEReceiveInterface::getRuntimeState()
{
  uint32_t runtime_state;
  readData(robot_data_, "runtime_state", runtime_state);
  return runtime_state;
}

double RTDEReceiveInterface::getStandardAnalogInput0()
{
  double standard_analog_input0;
  readData(robot_data_, "standard_analog_input0", standard_analog_input0);
  return standard_analog_input0;
}

double RTDEReceiveInterface::getStandardAnalogInput1()
{
  double standard_analog_input1;
  readData(robot_data_, "standard_analog_input1", standard_analog_input1);
  return standard_analog_input1;
}

double RTDEReceiveInterface::getStandardAnalogOutput0()
{
  double standard_analog_output0;
  readData(robot_data_, "standard_analog_output0", standard_analog_output0);
  return standard_analog_output0;
}

double RTDEReceiveInterface::getStandardAnalogOutput1()
{
  double standard_analog_output1;
  readData(robot_data_, "standard_analog_output1", standard_analog_output1);
  return standard_analog_output1;
}

double RTDEReceiveInterface::getPayload()
{
  double payload;
  readData(robot_data_,"payload", payload);
  return payload;
}

std::vector<double> RTDEReceiveInterface::getPayloadCog()
{
  vector3d_t payload_cog;
  readData(robot_data_,"payload_cog", payload_cog);
  return RTDEUtility::array_to_vector(payload_cog);
}

std::vector<double> RTDEReceiveInterface::getPayloadInertia()
{
  vector6d_t payload_inertia;
  readData(robot_data_,"payload_inertia", payload_inertia);
  return RTDEUtility::array_to_vector(payload_inertia);
}

bool RTDEReceiveInterface::isProtectiveStopped()
{
  if (robot_data_ != nullptr)
  {
    std::bitset<32> safety_status_bits(getSafetyStatusBits());
    return safety_status_bits.test(SafetyStatus::IS_PROTECTIVE_STOPPED);
  }
  else
  {
    throw std::logic_error("Please initialize the RobotState, before using it!");
  }
}

bool RTDEReceiveInterface::isEmergencyStopped()
{
  if (robot_data_ != nullptr)
  {
    std::bitset<32> safety_status_bits(getSafetyStatusBits());
    return safety_status_bits.test(SafetyStatus::IS_EMERGENCY_STOPPED);
  }
  else
  {
    throw std::logic_error("Please initialize the RobotState, before using it!");
  }
}

int RTDEReceiveInterface::getOutputIntRegister(int output_id)
{
  if (use_upper_range_registers_)
  {
    if (!isWithinBounds(output_id, 36, 43))
    {
      throw std::range_error(
          "The supported range of getOutputIntRegister() is [36-43], when using upper range, you specified: " +
          std::to_string(output_id));
    }
  }
  else
  {
    if (!isWithinBounds(output_id, 12, 19))
    {
      throw std::range_error(
          "The supported range of getOutputIntRegister() is [12-19], when using lower range you specified: " +
          std::to_string(output_id));
    }
  }
  std::string output_int_register_key = "output_int_register_" + std::to_string(output_id);
  int32_t output_int_register_val;
  readData(robot_data_,output_int_register_key, output_int_register_val);
  return output_int_register_val;
}

double RTDEReceiveInterface::getOutputDoubleRegister(int output_id)
{
  if (use_upper_range_registers_)
  {
    if (!isWithinBounds(output_id, 36, 43))
    {
      throw std::range_error(
          "The supported range of getOutputDoubleRegister() is [36-43], when using upper range, you specified: " +
          std::to_string(output_id));
    }
  }
  else
  {
    if (!isWithinBounds(output_id, 12, 19))
    {
      throw std::range_error(
          "The supported range of getOutputDoubleRegister() is [12-19], when using lower range you specified: " +
          std::to_string(output_id));
    }
  }

  std::string output_double_register_key = "output_double_register_" + std::to_string(output_id);
  double output_double_register_val;
  readData(robot_data_,output_double_register_key, output_double_register_val);
  return output_double_register_val;
}

std::vector<double> RTDEReceiveInterface::getFtRawWrench()
{
  vector6d_t ft_raw_wrench;
  readData(robot_data_,"ft_raw_wrench", ft_raw_wrench);
  return RTDEUtility::array_to_vector(ft_raw_wrench);
}

std::vector<double> RTDEReceiveInterface::getActualCurrentAsTorque()
{
  vector6d_t actual_current_as_torque;
  readData(robot_data_,"actual_current_as_torque", actual_current_as_torque);
  return RTDEUtility::array_to_vector(actual_current_as_torque);
}

double RTDEReceiveInterface::getSpeedScalingCombined()
{
  uint32_t runtime_state = getRuntimeState();

  if (runtime_state == RuntimeState::PAUSED)
  {
    pausing_state_ = PausingState::PAUSED;
  }
  else if (runtime_state == RuntimeState::PLAYING && pausing_state_ == PausingState::PAUSED)
  {
    speed_scaling_combined_ = 0.0;
    pausing_state_ = PausingState::RAMPUP;
  }

  if (pausing_state_ == PausingState::RAMPUP)
  {
    double speed_scaling_ramp = speed_scaling_combined_ + pausing_ramp_up_increment_;
    speed_scaling_combined_ = std::min(speed_scaling_ramp, getSpeedScaling() * getTargetSpeedFraction());

    if (speed_scaling_ramp > getSpeedScaling() * getTargetSpeedFraction())
    {
      pausing_state_ = PausingState::RUNNING;
    }
  }
  else if (runtime_state == RuntimeState::RESUMING)
  {
    speed_scaling_combined_ = 0.0;
  }
  else
  {
    speed_scaling_combined_ = getSpeedScaling() * getTargetSpeedFraction();
  }

  return speed_scaling_combined_;
}

}  // namespace ur_rtde
