#include <nanobind/nanobind.h>
#include <nanobind/stl/chrono.h>
#include <nanobind/stl/function.h>
#include <nanobind/stl/string.h>
#include <nanobind/stl/vector.h>

#ifdef RESTRICTED
#undef RESTRICTED
#endif

#include <ur_rtde/dashboard_client.h>
#include <ur_rtde/rtde_control_interface.h>
#include <ur_rtde/rtde_control_interface_doc.h>
#include <ur_rtde/rtde_io_interface.h>
#include <ur_rtde/rtde_io_interface_doc.h>
#include <ur_rtde/rtde_receive_interface.h>
#include <ur_rtde/rtde_receive_interface_doc.h>
#include <ur_rtde/script_client.h>

namespace py = nanobind;
using namespace ur_rtde;
namespace rtde_control
{
NB_MODULE(rtde_control, m)
{
    m.doc() = "Control a UR robot over RTDE, including motion, force mode, and script upload helpers.";

    py::class_<PathEntry> pentry(m, "PathEntry",
                                                             "Single waypoint entry used when building a blended multi-segment robot path.");
    pentry.def(py::init<PathEntry::eMoveType, PathEntry::ePositionType, std::vector<double>>(),
                         "Create a path entry from move type, coordinate type, and raw waypoint parameters.",
                         py::arg("move_type"), py::arg("position_type"), py::arg("parameters"))
            .def("toScriptCode", &PathEntry::toScriptCode,
                     "Render this path entry into the URScript fragment used by the controller.",
                     py::call_guard<py::gil_scoped_release>())
      .def("__repr__", [](const PathEntry &a) { return "<rtde_control.PathEntry>"; });
  py::enum_<PathEntry::eMoveType>(pentry, "eMoveType")
      .value("MoveJ", PathEntry::eMoveType::MoveJ)
      .value("MoveL", PathEntry::eMoveType::MoveL)
      .value("MoveP", PathEntry::eMoveType::MoveP)
      .value("MoveC", PathEntry::eMoveType::MoveC)
      .export_values();
  py::enum_<PathEntry::ePositionType>(pentry, "ePositionType")
      .value("PositionTcpPose", PathEntry::ePositionType::PositionTcpPose)
      .value("PositionJoints", PathEntry::ePositionType::PositionJoints)
      .export_values();

  py::class_<Path>(m, "Path", "Ordered collection of PathEntry objects used by movePath().")
     .def(py::init<>(), "Create an empty robot path.")
     .def("addEntry", &Path::addEntry, "Append a waypoint entry to the path.", py::arg("entry"),
         py::call_guard<py::gil_scoped_release>())
     .def("clear", &Path::clear, "Remove all waypoint entries from the path.",
         py::call_guard<py::gil_scoped_release>())
     .def("size", &Path::size, "Return the number of waypoint entries in the path.",
         py::call_guard<py::gil_scoped_release>())
     .def("waypoints", &Path::waypoints, "Return the raw waypoint parameter vectors in the path.",
         py::call_guard<py::gil_scoped_release>())
     .def("appendMovelPath", &Path::appendMovelPath, "Append a path expressed as linear TCP waypoints.",
         py::arg("path"), py::call_guard<py::gil_scoped_release>())
     .def("appendMovejPath", &Path::appendMovejPath, "Append a path expressed as joint-space waypoints.",
         py::arg("path"), py::call_guard<py::gil_scoped_release>())
     .def("toScriptCode", &Path::toScriptCode, "Render the full path as URScript code.",
         py::call_guard<py::gil_scoped_release>())
      .def("__repr__", [](const Path &a) { return "<rtde_control.Path>"; });

  py::class_<AsyncOperationStatus>(m, "AsyncOperationStatus",
	                               "Snapshot describing the state of an asynchronous robot command.")
	.def(py::init<int>(), "Wrap a raw asynchronous operation status value.")
	.def("value", &AsyncOperationStatus::value, "Return the raw encoded status value.",
	     py::call_guard<py::gil_scoped_release>())
	.def("isAsyncOperationRunning", &AsyncOperationStatus::isAsyncOperationRunning,
	     "Return true while the asynchronous robot operation is still running.",
	     py::call_guard<py::gil_scoped_release>())
	.def("operationId", &AsyncOperationStatus::operationId, "Return the identifier of the tracked operation.",
	     py::call_guard<py::gil_scoped_release>())
	.def("changeCount", &AsyncOperationStatus::changeCount,
	     "Return how many state transitions have been observed for this operation.",
	     py::call_guard<py::gil_scoped_release>())
	.def("progress", &AsyncOperationStatus::progress, "Return operation progress as reported by the robot.",
	     py::call_guard<py::gil_scoped_release>())
	.def("equals", &AsyncOperationStatus::equals, py::arg("other"), py::call_guard<py::gil_scoped_release>())
	.def("__repr__", [](const AsyncOperationStatus &a) { return "<rtde_control.AsyncOperationStatus>"; });


  py::class_<RTDEControlInterface> control(
     m, "RTDEControlInterface",
     "High-level RTDE control API for robot motion, force mode, watchdogs, and kinematics.");
     py::enum_<RTDEControlInterface::Flags>(control, "Flags", py::is_arithmetic(), py::is_flag())
      .value("FLAG_UPLOAD_SCRIPT", RTDEControlInterface::Flags::FLAG_UPLOAD_SCRIPT)
      .value("FLAG_USE_EXT_UR_CAP", RTDEControlInterface::Flags::FLAG_USE_EXT_UR_CAP)
      .value("FLAG_VERBOSE", RTDEControlInterface::Flags::FLAG_VERBOSE)
      .value("FLAG_UPPER_RANGE_REGISTERS", RTDEControlInterface::Flags::FLAG_UPPER_RANGE_REGISTERS)
      .value("FLAG_NO_WAIT", RTDEControlInterface::Flags::FLAG_NO_WAIT)
      .value("FLAG_CUSTOM_SCRIPT", RTDEControlInterface::Flags::FLAG_CUSTOM_SCRIPT)
      .value("FLAG_NO_EXT_FT", RTDEControlInterface::Flags::FLAG_NO_EXT_FT)
      .value("FLAG_DISABLE_REMOTE_CONTROL_CHECK", RTDEControlInterface::Flags::FLAG_DISABLE_REMOTE_CONTROL_CHECK)
      .value("FLAGS_DEFAULT", RTDEControlInterface::Flags::FLAGS_DEFAULT)
      .export_values();

  py::enum_<RTDEControlInterface::Feature>(control, "Feature")
      .value("FEATURE_BASE", RTDEControlInterface::Feature::FEATURE_BASE)
      .value("FEATURE_TOOL", RTDEControlInterface::Feature::FEATURE_TOOL)
      .value("FEATURE_CUSTOM", RTDEControlInterface::Feature::FEATURE_CUSTOM)
      .export_values();

    control.def(py::init<std::string, double, uint16_t, int, int>(),
	          "Connect a control client to a robot and configure the update frequency and controller flags.", py::arg("hostname"),
	          py::arg("frequency") = -1.0,
              py::arg("flags") = RTDEControlInterface::Flags::FLAGS_DEFAULT,
              py::arg("ur_cap_port") = 50002, py::arg("rt_priority") = 0);
  control.def("disconnect", &RTDEControlInterface::disconnect, DOC(ur_rtde, RTDEControlInterface, disconnect),py::call_guard<py::gil_scoped_release>());
  control.def("reconnect", &RTDEControlInterface::reconnect, DOC(ur_rtde, RTDEControlInterface, reconnect),
           py::call_guard<py::gil_scoped_release>());
  control.def("isConnected", &RTDEControlInterface::isConnected, DOC(ur_rtde, RTDEControlInterface, isConnected),
           py::call_guard<py::gil_scoped_release>());
  control.def("sendCustomScriptFunction", &RTDEControlInterface::sendCustomScriptFunction,
           DOC(ur_rtde, RTDEControlInterface, sendCustomScriptFunction), py::call_guard<py::gil_scoped_release>());
  control.def("sendCustomScript", &RTDEControlInterface::sendCustomScript,
           DOC(ur_rtde, RTDEControlInterface, sendCustomScript), py::call_guard<py::gil_scoped_release>());
  control.def("sendCustomScriptFile", &RTDEControlInterface::sendCustomScriptFile,
           DOC(ur_rtde, RTDEControlInterface, sendCustomScriptFile), py::call_guard<py::gil_scoped_release>());
  control.def("setCustomScriptFile", &RTDEControlInterface::setCustomScriptFile,
           DOC(ur_rtde, RTDEControlInterface, setCustomScriptFile), py::call_guard<py::gil_scoped_release>());
  control.def("stopScript", &RTDEControlInterface::stopScript, DOC(ur_rtde, RTDEControlInterface, stopScript),
           py::call_guard<py::gil_scoped_release>());
  control.def("reuploadScript", &RTDEControlInterface::reuploadScript, DOC(ur_rtde, RTDEControlInterface, reuploadScript),
           py::call_guard<py::gil_scoped_release>());
  control.def("moveJ",
           (bool (RTDEControlInterface::*)(const std::vector<std::vector<double>> &path, bool asynchronous)) & RTDEControlInterface::moveJ,
           DOC(ur_rtde, RTDEControlInterface, moveJ_2), py::arg("path"), py::arg("asynchronous") = false, py::call_guard<py::gil_scoped_release>());
  control.def("movePath",
           (bool (RTDEControlInterface::*)(const Path &path, bool asynchronous)) & RTDEControlInterface::movePath, DOC(ur_rtde, RTDEControlInterface, movePath),
           "", py::arg("path"), py::arg("asynchronous") = false, py::call_guard<py::gil_scoped_release>());
  control.def("moveJ",
           (bool (RTDEControlInterface::*)(const std::vector<double> &q, double speed, double acceleration, bool asynchronous)) &
               RTDEControlInterface::moveJ,
           DOC(ur_rtde, RTDEControlInterface, moveJ), py::arg("q"), py::arg("speed") = 1.05,
           py::arg("acceleration") = 1.4, py::arg("asynchronous") = false, py::call_guard<py::gil_scoped_release>());
  control.def("moveJ_IK", &RTDEControlInterface::moveJ_IK, DOC(ur_rtde, RTDEControlInterface, moveJ_IK), py::arg("pose"),
           py::arg("speed") = 1.05, py::arg("acceleration") = 1.4, py::arg("asynchronous") = false, py::call_guard<py::gil_scoped_release>());
  control.def("moveL",
           (bool (RTDEControlInterface::*)(const std::vector<std::vector<double>> &path, bool asynchronous)) & RTDEControlInterface::moveL,
           DOC(ur_rtde, RTDEControlInterface, moveL_2), py::arg("path"), py::arg("asynchronous") = false, py::call_guard<py::gil_scoped_release>());
  control.def("moveL",
           (bool (RTDEControlInterface::*)(const std::vector<double> &pose, double speed, double acceleration, bool asynchronous)) &
               RTDEControlInterface::moveL,
           DOC(ur_rtde, RTDEControlInterface, moveL), py::arg("pose"), py::arg("speed") = 0.25,
           py::arg("acceleration") = 1.2, py::arg("asynchronous") = false, py::call_guard<py::gil_scoped_release>());
  control.def("moveL_FK", &RTDEControlInterface::moveL_FK, DOC(ur_rtde, RTDEControlInterface, moveL_FK), py::arg("q"),
           py::arg("speed") = 0.25, py::arg("acceleration") = 1.2, py::arg("asynchronous") = false, py::call_guard<py::gil_scoped_release>());
  control.def("speedJ", &RTDEControlInterface::speedJ, DOC(ur_rtde, RTDEControlInterface, speedJ), py::arg("qd"),
           py::arg("acceleration") = 0.5, py::arg("time") = 0.0, py::call_guard<py::gil_scoped_release>());
  control.def("speedL", &RTDEControlInterface::speedL, DOC(ur_rtde, RTDEControlInterface, speedL), py::arg("xd"),
           py::arg("acceleration") = 0.25, py::arg("time") = 0.0, py::call_guard<py::gil_scoped_release>());
  control.def("speedStop", &RTDEControlInterface::speedStop, py::arg("a") = 10.0, DOC(ur_rtde, RTDEControlInterface, speedStop),
           py::call_guard<py::gil_scoped_release>());
  control.def("servoJ", &RTDEControlInterface::servoJ, DOC(ur_rtde, RTDEControlInterface, servoJ),
           py::call_guard<py::gil_scoped_release>());
  control.def("servoL", &RTDEControlInterface::servoL, DOC(ur_rtde, RTDEControlInterface, servoL),
           py::call_guard<py::gil_scoped_release>());
  control.def("servoC", &RTDEControlInterface::servoC, DOC(ur_rtde, RTDEControlInterface, servoC), py::arg("pose"),
           py::arg("speed") = 0.25, py::arg("acceleration") = 1.2, py::arg("blend") = 0.0,
           py::call_guard<py::gil_scoped_release>());
  control.def("servoStop", &RTDEControlInterface::servoStop, py::arg("a") = 10.0, DOC(ur_rtde, RTDEControlInterface, servoStop),
           py::call_guard<py::gil_scoped_release>());
  control.def("forceMode", &RTDEControlInterface::forceMode, DOC(ur_rtde, RTDEControlInterface, forceMode),
           py::call_guard<py::gil_scoped_release>());
  control.def("forceModeStop", &RTDEControlInterface::forceModeStop, DOC(ur_rtde, RTDEControlInterface, forceModeStop),
           py::call_guard<py::gil_scoped_release>());
  control.def("forceModeSetDamping", &RTDEControlInterface::forceModeSetDamping,
           DOC(ur_rtde, RTDEControlInterface, forceModeSetDamping), py::call_guard<py::gil_scoped_release>());
  control.def("toolContact", &RTDEControlInterface::toolContact, DOC(ur_rtde, RTDEControlInterface, toolContact),
           py::call_guard<py::gil_scoped_release>());
  control.def("getTargetWaypoint", &RTDEControlInterface::getTargetWaypoint,
           DOC(ur_rtde, RTDEControlInterface, getTargetWaypoint), py::call_guard<py::gil_scoped_release>());
  control.def("getActualJointPositionsHistory", &RTDEControlInterface::getActualJointPositionsHistory,
           DOC(ur_rtde, RTDEControlInterface, getActualJointPositionsHistory), py::call_guard<py::gil_scoped_release>());
  control.def("getStepTime", &RTDEControlInterface::getStepTime, DOC(ur_rtde, RTDEControlInterface, getStepTime),
           py::call_guard<py::gil_scoped_release>());
  control.def("teachMode", &RTDEControlInterface::teachMode, DOC(ur_rtde, RTDEControlInterface, teachMode),
           py::call_guard<py::gil_scoped_release>());
  control.def("endTeachMode", &RTDEControlInterface::endTeachMode, DOC(ur_rtde, RTDEControlInterface, endTeachMode),
           py::call_guard<py::gil_scoped_release>());
  control.def("isProgramRunning", &RTDEControlInterface::isProgramRunning, DOC(ur_rtde, RTDEControlInterface, isProgramRunning),
           py::call_guard<py::gil_scoped_release>());
  control.def("forceModeSetGainScaling", &RTDEControlInterface::forceModeSetGainScaling,
           DOC(ur_rtde, RTDEControlInterface, forceModeSetGainScaling), py::call_guard<py::gil_scoped_release>());
  control.def("zeroFtSensor", &RTDEControlInterface::zeroFtSensor, DOC(ur_rtde, RTDEControlInterface, zeroFtSensor),
           py::call_guard<py::gil_scoped_release>());
  control.def("setPayload", &RTDEControlInterface::setPayload, DOC(ur_rtde, RTDEControlInterface, setPayload),
           py::call_guard<py::gil_scoped_release>());
  control.def("setTcp", &RTDEControlInterface::setTcp, DOC(ur_rtde, RTDEControlInterface, setTcp),
           py::call_guard<py::gil_scoped_release>());
  control.def("getInverseKinematics", &RTDEControlInterface::getInverseKinematics,
           DOC(ur_rtde, RTDEControlInterface, getInverseKinematics),
              py::arg("x"), py::arg("qnear") = std::vector<double>(),
           py::arg("max_position_error") = 1e-10, py::arg("max_orientation_error") = 1e-10,
           py::call_guard<py::gil_scoped_release>());
  control.def("poseTrans", &RTDEControlInterface::poseTrans,
           DOC(ur_rtde, RTDEControlInterface, poseTrans), py::arg("p_from"), py::arg("p_from_to"),
           py::call_guard<py::gil_scoped_release>());
  control.def("triggerProtectiveStop", &RTDEControlInterface::triggerProtectiveStop,
           DOC(ur_rtde, RTDEControlInterface, triggerProtectiveStop), py::call_guard<py::gil_scoped_release>());
  control.def("stopL", &RTDEControlInterface::stopL,
           DOC(ur_rtde, RTDEControlInterface, stopL), py::arg("a") = 10.0, py::arg("asynchronous") = false, py::call_guard<py::gil_scoped_release>());
  control.def("stopJ", &RTDEControlInterface::stopJ,
           DOC(ur_rtde, RTDEControlInterface, stopJ), py::arg("a") = 2.0, py::arg("asynchronous") = false, py::call_guard<py::gil_scoped_release>());
  control.def("setWatchdog", &RTDEControlInterface::setWatchdog,
           DOC(ur_rtde, RTDEControlInterface, setWatchdog), py::arg("min_frequency") = 10.0,
           py::call_guard<py::gil_scoped_release>());
  control.def("kickWatchdog", &RTDEControlInterface::kickWatchdog,
           DOC(ur_rtde, RTDEControlInterface, kickWatchdog), py::call_guard<py::gil_scoped_release>());
  control.def("isPoseWithinSafetyLimits", &RTDEControlInterface::isPoseWithinSafetyLimits,
           DOC(ur_rtde, RTDEControlInterface, isPoseWithinSafetyLimits), py::call_guard<py::gil_scoped_release>());
  control.def("isJointsWithinSafetyLimits", &RTDEControlInterface::isJointsWithinSafetyLimits,
           DOC(ur_rtde, RTDEControlInterface, isJointsWithinSafetyLimits), py::call_guard<py::gil_scoped_release>());
  control.def("getJointTorques", &RTDEControlInterface::getJointTorques,
           DOC(ur_rtde, RTDEControlInterface, getJointTorques), py::call_guard<py::gil_scoped_release>());
  control.def("getTCPOffset", &RTDEControlInterface::getTCPOffset, DOC(ur_rtde, RTDEControlInterface, getTCPOffset),
              py::call_guard<py::gil_scoped_release>());
  control.def("getForwardKinematics", &RTDEControlInterface::getForwardKinematics, DOC(ur_rtde, RTDEControlInterface, getForwardKinematics),
              py::arg("q") = std::vector<double>(),py::arg("tcp_offset") = std::vector<double>(),
                  py::call_guard<py::gil_scoped_release>());
  control.def("isSteady", &RTDEControlInterface::isSteady, DOC(ur_rtde, RTDEControlInterface, isSteady), py::call_guard<py::gil_scoped_release>());
  control.def("moveUntilContact", &RTDEControlInterface::moveUntilContact, DOC(ur_rtde, RTDEControlInterface, moveUntilContact), py::arg("xd"),
              py::arg("direction") = std::vector<double>{0, 0, 0, 0, 0, 0}, py::arg("acceleration") = 1.2,
              py::call_guard<py::gil_scoped_release>());
  control.def("jogStart", &RTDEControlInterface::jogStart, DOC(ur_rtde, RTDEControlInterface, jogStart), py::arg("speeds"),
              py::arg("feature") = RTDEControlInterface::Feature::FEATURE_BASE,
              py::arg("acc") = 0.5,
              py::arg("custom_frame") = std::vector<double>{0, 0, 0, 0, 0, 0},
              py::call_guard<py::gil_scoped_release>());
  control.def("jogStop", &RTDEControlInterface::jogStop, DOC(ur_rtde, RTDEControlInterface, jogStop), py::call_guard<py::gil_scoped_release>());
  control.def("freedriveMode", &RTDEControlInterface::freedriveMode, py::arg("free_axes") = std::vector<int>{1, 1, 1, 1, 1, 1},
              py::arg("feature") = std::vector<double>{0, 0, 0, 0, 0, 0}, py::call_guard<py::gil_scoped_release>());
  control.def("endFreedriveMode", &RTDEControlInterface::endFreedriveMode, py::call_guard<py::gil_scoped_release>());
  control.def("getFreedriveStatus", &RTDEControlInterface::getFreedriveStatus, py::call_guard<py::gil_scoped_release>());
  control.def("ftRtdeInputEnable", &RTDEControlInterface::ftRtdeInputEnable, py::arg("enable"),
              py::arg("sensor_mass") = 0.0,
              py::arg("sensor_measuring_offset") = std::vector<double>{0.0, 0.0, 0.0},
              py::arg("sensor_cog") = std::vector<double>{0.0, 0.0, 0.0},
              py::call_guard<py::gil_scoped_release>());
  control.def("enableExternalFtSensor", &RTDEControlInterface::enableExternalFtSensor, py::arg("enable"),
              py::arg("sensor_mass") = 0.0,
              py::arg("sensor_measuring_offset") = std::vector<double>{0.0, 0.0, 0.0},
              py::arg("sensor_cog") = std::vector<double>{0.0, 0.0, 0.0},
              py::call_guard<py::gil_scoped_release>());
  control.def("setExternalForceTorque", &RTDEControlInterface::setExternalForceTorque, py::call_guard<py::gil_scoped_release>());
  control.def("getAsyncOperationProgress", &RTDEControlInterface::getAsyncOperationProgress, DOC(ur_rtde, RTDEControlInterface, getAsyncOperationProgress), py::call_guard<py::gil_scoped_release>());
  control.def("getAsyncOperationProgressEx", &RTDEControlInterface::getAsyncOperationProgressEx, DOC(ur_rtde, RTDEControlInterface, getAsyncOperationProgressEx), py::call_guard<py::gil_scoped_release>());
  control.def("getRobotStatus", &RTDEControlInterface::getRobotStatus, DOC(ur_rtde, RTDEControlInterface, getRobotStatus), py::call_guard<py::gil_scoped_release>());
  control.def("getActualToolFlangePose", &RTDEControlInterface::getActualToolFlangePose, py::call_guard<py::gil_scoped_release>());
  control.def("setGravity", &RTDEControlInterface::setGravity, py::call_guard<py::gil_scoped_release>());
  control.def("initPeriod", &RTDEControlInterface::initPeriod, py::call_guard<py::gil_scoped_release>());
  control.def("waitPeriod", &RTDEControlInterface::waitPeriod, py::call_guard<py::gil_scoped_release>());
  control.def("getInverseKinematicsHasSolution", &RTDEControlInterface::getInverseKinematicsHasSolution,
              py::arg("x"), py::arg("qnear") = std::vector<double>(),
              py::arg("max_position_error") = 1e-10, py::arg("max_orientation_error") = 1e-10,
              py::call_guard<py::gil_scoped_release>());
  control.def("setTargetPayload", &RTDEControlInterface::setTargetPayload,
              py::arg("mass"), py::arg("cog") = std::vector<double>(),
              py::arg("inertia") = std::vector<double>{0.0, 0.0, 0.0, 0.0, 0.0, 0.0},
              py::call_guard<py::gil_scoped_release>());
  control.def("directTorque", &RTDEControlInterface::directTorque,
              py::arg("torque"), py::arg("friction_comp") = true,
              py::call_guard<py::gil_scoped_release>());
  control.def("getMassMatrix", &RTDEControlInterface::getMassMatrix,
              py::arg("q") = std::vector<double>(), py::arg("include_rotors_inertia") = false,
              py::call_guard<py::gil_scoped_release>());
  control.def("getCoriolisAndCentrifugalTorques", &RTDEControlInterface::getCoriolisAndCentrifugalTorques,
              py::arg("q") = std::vector<double>(), py::arg("qd") = std::vector<double>(),
              py::call_guard<py::gil_scoped_release>());
  control.def("getTargetJointAccelerations", &RTDEControlInterface::getTargetJointAccelerations,
              py::call_guard<py::gil_scoped_release>());
  control.def("getJacobian", &RTDEControlInterface::getJacobian,
              py::arg("pos") = std::vector<double>(), py::arg("tcp") = std::vector<double>(),
              py::call_guard<py::gil_scoped_release>());
  control.def("getJacobianTimeDerivative", &RTDEControlInterface::getJacobianTimeDerivative,
              py::arg("pos") = std::vector<double>(), py::arg("vel") = std::vector<double>(), py::arg("tcp") = std::vector<double>(),
              py::call_guard<py::gil_scoped_release>());
  control.def("__repr__", [](const RTDEControlInterface &a) { return "<rtde_control.RTDEControlInterface>"; });
  control.def("startContactDetection", &RTDEControlInterface::startContactDetection, py::arg("direction") = std::vector<double>{0, 0, 0, 0, 0, 0}, py::call_guard<py::gil_scoped_release>());
  control.def("readContactDetection", &RTDEControlInterface::readContactDetection, py::call_guard<py::gil_scoped_release>());
  control.def("stopContactDetection", &RTDEControlInterface::stopContactDetection, py::call_guard<py::gil_scoped_release>());
}
};  // namespace rtde_control
