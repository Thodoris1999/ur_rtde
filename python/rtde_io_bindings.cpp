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
namespace rtde_io
{
NB_MODULE(rtde_io, m)
{
  m.doc() = "Control robot digital outputs, analog outputs, and RTDE input registers.";
  py::class_<RTDEIOInterface>(m, "RTDEIOInterface",
                              "RTDE-based interface for controlling IO and input registers on the robot.")
      .def(py::init<std::string, bool, bool>(),
           "Connect an IO client for writing robot outputs and input registers.", py::arg("hostname"), py::arg("verbose") = false,
           py::arg("use_upper_range_registers") = false)
      .def("reconnect", &RTDEIOInterface::reconnect, DOC(ur_rtde, RTDEIOInterface, reconnect),
           py::call_guard<py::gil_scoped_release>())
      .def("disconnect", &RTDEIOInterface::disconnect, "Close the RTDE IO connection.",
           py::call_guard<py::gil_scoped_release>())
      .def("isConnected", &RTDEIOInterface::isConnected, "Return true if the RTDE IO connection is active.",
           py::call_guard<py::gil_scoped_release>())
      .def("setStandardDigitalOut", &RTDEIOInterface::setStandardDigitalOut,
           DOC(ur_rtde, RTDEIOInterface, setStandardDigitalOut), py::call_guard<py::gil_scoped_release>())
      .def("setToolDigitalOut", &RTDEIOInterface::setToolDigitalOut, DOC(ur_rtde, RTDEIOInterface, setToolDigitalOut),
           py::call_guard<py::gil_scoped_release>())
      .def("setSpeedSlider", &RTDEIOInterface::setSpeedSlider, DOC(ur_rtde, RTDEIOInterface, setSpeedSlider),
           py::call_guard<py::gil_scoped_release>())
      .def("setAnalogOutputVoltage", &RTDEIOInterface::setAnalogOutputVoltage,
           DOC(ur_rtde, RTDEIOInterface, setAnalogOutputVoltage), py::call_guard<py::gil_scoped_release>())
      .def("setAnalogOutputCurrent", &RTDEIOInterface::setAnalogOutputCurrent,
           DOC(ur_rtde, RTDEIOInterface, setAnalogOutputCurrent), py::call_guard<py::gil_scoped_release>())
      .def("setConfigurableDigitalOut", &RTDEIOInterface::setConfigurableDigitalOut,
           DOC(ur_rtde, RTDEIOInterface, setConfigurableDigitalOut),
           py::call_guard<py::gil_scoped_release>())
      .def("setInputIntRegister", &RTDEIOInterface::setInputIntRegister,
           DOC(ur_rtde, RTDEIOInterface, setInputIntRegister),
           py::call_guard<py::gil_scoped_release>())
      .def("setInputDoubleRegister", &RTDEIOInterface::setInputDoubleRegister,
           DOC(ur_rtde, RTDEIOInterface, setInputDoubleRegister),
           py::call_guard<py::gil_scoped_release>())
      .def("__repr__", [](const RTDEIOInterface &a) { return "<rtde_io.RTDEIOInterface>"; });
}
};  // namespace rtde_io
