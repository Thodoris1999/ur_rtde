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
namespace script_client
{
NB_MODULE(script_client, m)
{
  m.doc() = "Upload, inspect, and send URScript programs to the robot controller.";
  py::class_<ScriptClient>(m, "ScriptClient",
                           "Client for pushing URScript source or commands directly to the script interface.")
      .def(py::init<std::string, uint32_t, uint32_t, int, bool>(),
           "Create a script client for a robot and controller software version.", py::arg("hostname"),
           py::arg("major_control_version"), py::arg("minor_control_version"), py::arg("port") = 30003,
           py::arg("verbose") = false)
      .def("connect", &ScriptClient::connect, "Open the socket connection to the robot script port.",
           py::call_guard<py::gil_scoped_release>())
      .def("isConnected", &ScriptClient::isConnected, "Return true if the script socket is connected.",
           py::call_guard<py::gil_scoped_release>())
      .def("disconnect", &ScriptClient::disconnect, "Close the script socket connection.",
           py::call_guard<py::gil_scoped_release>())
      .def("setScriptFile", (void (ScriptClient::*)(const std::string &)) & ScriptClient::setScriptFile,
           "Configure a custom script file to be sent by sendScript().", py::arg("file_name"),
           py::call_guard<py::gil_scoped_release>())
      .def("sendScript", (bool (ScriptClient::*)()) & ScriptClient::sendScript,
           "Send the built-in control script or the configured custom script file.",
           py::call_guard<py::gil_scoped_release>())
      .def("sendScript", (bool (ScriptClient::*)(const std::string &file_name)) & ScriptClient::sendScript,
           "Send a specific URScript file immediately.", py::arg("file_name"),
           py::call_guard<py::gil_scoped_release>())
      .def("sendScriptCommand", &ScriptClient::sendScriptCommand,
           "Send a single URScript command string over the active script connection.",
           py::call_guard<py::gil_scoped_release>())
      .def("getScript", &ScriptClient::getScript,
           "Return the current control script text after internal substitutions and injections.",
           py::call_guard<py::gil_scoped_release>())
      .def("__repr__", [](const ScriptClient &a) { return "<script_client.ScriptClient>"; });
}
};  // namespace script_client
