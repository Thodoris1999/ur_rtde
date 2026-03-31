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
namespace dashboard_client
{
NB_MODULE(dashboard_client, m)
{
  m.doc() = "Interact with the UR dashboard server for program control, power state, and safety commands.";
  py::class_<DashboardClient>(m, "DashboardClient",
            "Client for the robot dashboard server used for operational and safety commands.")
   .def(py::init<std::string, int, bool>(),
     "Create a dashboard client for a robot hostname and dashboard port.", py::arg("hostname"),
     py::arg("port") = 29999, py::arg("verbose") = false)
   .def("connect", &DashboardClient::connect, "Connect to the dashboard server with a timeout in milliseconds.",
     py::arg("timeout_ms") = 2000, py::call_guard<py::gil_scoped_release>())
   .def("isConnected", &DashboardClient::isConnected, "Return true if the dashboard socket is connected.",
     py::call_guard<py::gil_scoped_release>())
   .def("disconnect", &DashboardClient::disconnect, "Close the dashboard connection.",
     py::call_guard<py::gil_scoped_release>())
   .def("send", &DashboardClient::send, "Send a raw dashboard command string.",
     py::call_guard<py::gil_scoped_release>())
   .def("receive", &DashboardClient::receive, "Receive a raw reply line from the dashboard server.",
     py::call_guard<py::gil_scoped_release>())
   .def("loadURP", &DashboardClient::loadURP,
     "Load a URP program and its associated installation on the controller.",
     py::arg("urp_name"), py::call_guard<py::gil_scoped_release>())
   .def("play", &DashboardClient::play, "Start the loaded program.", py::call_guard<py::gil_scoped_release>())
   .def("stop", &DashboardClient::stop, "Stop the running program.", py::call_guard<py::gil_scoped_release>())
   .def("pause", &DashboardClient::pause, "Pause the running program.", py::call_guard<py::gil_scoped_release>())
   .def("quit", &DashboardClient::quit, "Tell the controller to close the dashboard connection.",
     py::call_guard<py::gil_scoped_release>())
   .def("shutdown", &DashboardClient::shutdown, "Shut down the robot and controller.",
     py::call_guard<py::gil_scoped_release>())
   .def("running", &DashboardClient::running, "Return true if a robot program is currently running.",
     py::call_guard<py::gil_scoped_release>())
   .def("popup", &DashboardClient::popup, "Show a popup message on the robot teach pendant.", py::arg("message"),
     py::call_guard<py::gil_scoped_release>())
   .def("closePopup", &DashboardClient::closePopup, "Close the currently displayed popup.",
     py::call_guard<py::gil_scoped_release>())
   .def("closeSafetyPopup", &DashboardClient::closeSafetyPopup, "Close the active safety popup.",
     py::call_guard<py::gil_scoped_release>())
   .def("powerOn", &DashboardClient::powerOn, "Power on the robot arm.", py::call_guard<py::gil_scoped_release>())
   .def("powerOff", &DashboardClient::powerOff, "Power off the robot arm.", py::call_guard<py::gil_scoped_release>())
   .def("brakeRelease", &DashboardClient::brakeRelease, "Release the robot brakes.",
     py::call_guard<py::gil_scoped_release>())
   .def("unlockProtectiveStop", &DashboardClient::unlockProtectiveStop,
     "Close the popup and unlock a protective stop when the controller allows it.",
     py::call_guard<py::gil_scoped_release>())
   .def("restartSafety", &DashboardClient::restartSafety,
     "Restart the robot safety system after a safety fault or violation.",
     py::call_guard<py::gil_scoped_release>())
   .def("polyscopeVersion", &DashboardClient::polyscopeVersion, "Return the PolyScope version string.",
     py::call_guard<py::gil_scoped_release>())
   .def("programState", &DashboardClient::programState, "Return the current dashboard program state.",
     py::call_guard<py::gil_scoped_release>())
   .def("robotmode", &DashboardClient::robotmode, "Return the current robot mode string.",
     py::call_guard<py::gil_scoped_release>())
   .def("getRobotModel", &DashboardClient::getRobotModel, "Return the robot model identifier.",
     py::call_guard<py::gil_scoped_release>())
   .def("getLoadedProgram", &DashboardClient::getLoadedProgram, "Return the path of the loaded program.",
     py::call_guard<py::gil_scoped_release>())
   .def("safetymode", &DashboardClient::safetymode, "Return the current safety mode string.",
     py::call_guard<py::gil_scoped_release>())
   .def("safetystatus", &DashboardClient::safetystatus,
     "Return the detailed safety status string reported by the controller.",
     py::call_guard<py::gil_scoped_release>())
   .def("addToLog", &DashboardClient::addToLog, "Append a message to the controller log history.",
     py::arg("message"), py::call_guard<py::gil_scoped_release>())
   .def("isProgramSaved", &DashboardClient::isProgramSaved, "Return true if the active program is saved.",
     py::call_guard<py::gil_scoped_release>())
   .def("isInRemoteControl", &DashboardClient::isInRemoteControl,
     "Return true when the robot is currently in remote control mode.",
     py::call_guard<py::gil_scoped_release>())
   .def("setUserRole", &DashboardClient::setUserRole, "Set the dashboard user role.", py::arg("role"),
     py::call_guard<py::gil_scoped_release>())
   .def("getSerialNumber", &DashboardClient::getSerialNumber, "Return the robot serial number.",
     py::call_guard<py::gil_scoped_release>())
      .def("__repr__", [](const DashboardClient &a) { return "<dashboard_client.DashboardClient>"; });
}
};  // namespace dashboard_client
