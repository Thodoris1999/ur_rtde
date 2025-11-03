// -- BEGIN LICENSE BLOCK ----------------------------------------------
// Copyright 2021 Universal Robots A/S
//
// Redistribution and use in source and binary forms, with or without
// modification, are permitted provided that the following conditions are met:
//
//    * Redistributions of source code must retain the above copyright
//      notice, this list of conditions and the following disclaimer.
//
//    * Redistributions in binary form must reproduce the above copyright
//      notice, this list of conditions and the following disclaimer in the
//      documentation and/or other materials provided with the distribution.
//
//    * Neither the name of the {copyright_holder} nor the names of its
//      contributors may be used to endorse or promote products derived from
//      this software without specific prior written permission.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
// AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
// IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
// ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
// LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
// CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
// SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
// INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
// CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
// ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
// POSSIBILITY OF SUCH DAMAGE.
// -- END LICENSE BLOCK ------------------------------------------------

#include <ur_rtde/rtde_log_handler.h>
#include <stdio.h>
#include <chrono>
#include <string>
#include <sstream>
#include <iomanip>
#include <filesystem>
#include <ctime>

namespace urcl
{

RTDELogHandler::RTDELogHandler() = default;

void RTDELogHandler::log(const char* file, int line, LogLevel loglevel, const char* log)
{
  std::stringstream time_ss;
  time_t now = time(nullptr);
  time_ss << std::put_time(localtime(&now), "%T");
  std::string time_now = time_ss.str();
  std::string filename = std::filesystem::path(file).stem();

  switch (loglevel)
  {
    case LogLevel::INFO:
      printf("[%s] %s \033[1m%s\033[0m: %s \n", time_now.c_str(), "INFO", filename.c_str(), log);
      break;
    case LogLevel::DEBUG:
      printf("\033[36m[%s] %s \033[1m%s\033[0m: %s \033[0m\n", time_now.c_str(), "DEBUG", filename.c_str(), log);
      break;
    case LogLevel::WARN:
      printf("\033[33m[%s] %s \033[1m%s\033[0m: %s \033[0m\n", time_now.c_str(), "WARN", filename.c_str(), log);
      break;
    case LogLevel::ERROR:
      printf("\033[31m[%s] %s \033[1m%s\033[0m: %s \033[0m\n", time_now.c_str(), "ERROR", filename.c_str(), log);
      break;
    case LogLevel::FATAL:
      printf("\033[31m[%s] %s \033[1m%s\033[0m: %s \033[0m\n", time_now.c_str(), "FATAL", filename.c_str(), log);
      break;
    default:
      break;
  }
}

}  // namespace urcl
