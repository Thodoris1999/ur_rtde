#include <ur_rtde/robot_state.h>
#include <ur_rtde/rtde.h>
#include <ur_rtde/rtde_receive_interface.h>
#include <ur_rtde/rtde_utility.h>
#include <ur_client_library/rtde/rtde_client.h>
#include <ur_client_library/rtde/rtde_package.h>
#include <ur_client_library/types.h>

#include <bitset>
#include <chrono>
#include <iostream>
#include <iomanip>
#include <thread>
#include <fstream>

using namespace urcl;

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
  // Check if realtime kernel is available and set realtime priority for the interface.
  if (RTDEUtility::isRealtimeKernelAvailable())
  {
    if (!RTDEUtility::setRealtimePriority(rt_priority_))
    {
      std::cerr << "RTDEReceiveInterface: Warning! Failed to set realtime priority even though a realtime kernel is "
                   "available." << std::endl;
    }
    else
    {
      if (verbose_)
      {
        std::cout << "RTDEReceiveInterface: realtime priority set successfully!" << std::endl;
      }
    }
  }
  else
  {
    if (verbose_)
    {
      std::cout << "RTDEReceiveInterface: realtime kernel not found, consider using a realtime kernel for better "
                   "performance."
                << std::endl;
    }
  }
  // Setup output recipes
  setupRecipes();
  // Note that the input recipes are empty for the receive interface.
  std::vector<std::string> input_recipes = {};

  rtde_ = std::make_shared<urcl::rtde_interface::RTDEClient>(hostname, notifier_, variables_, input_recipes, frequency_);
  const unsigned long max_connection_attempts = 10;
  rtde_->init(max_connection_attempts);

  // Set delta time to be used by recordCallback
  delta_time_ = 1 / frequency_;

  // Init pausing state
  pausing_state_ = PausingState::RUNNING;
  pausing_ramp_up_increment_ = 0.01;

  if (use_upper_range_registers_)
    register_offset_ = 24;
  else
    register_offset_ = 0;

  // Start RTDE data synchronization
  rtde_->start();

  // Start executing receiveCallback
  th_.start(std::bind(&RTDEReceiveInterface::receiveCallback, this, std::placeholders::_1));

  // Wait until the first robot state has been received
  std::this_thread::sleep_for(std::chrono::microseconds(100));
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
      robot_data_ = std::move(data_pkg);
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

  /*for (size_t i=0; i < record_variables_.size() ; i++)
  {
      uint16_t entry_size = robot_data_->getStateEntrySize(record_variables_[i]);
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
  }*/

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
  /*while (!*stop_thread)
  {
    auto t_start = std::chrono::steady_clock::now();
    for (size_t i=0; i < record_variables_.size() ; i++)
    {
      std::string entry_str = robot_data_->toString()->getStateEntryString(record_variables_[i]);
      *file_recording_ << entry_str;
      if (i != record_variables_.size() - 1)  // No comma at the end of line
        *file_recording_ << ",";
    }
    *file_recording_ << std::endl;  // End row
    waitPeriod(t_start);
    }*/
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
