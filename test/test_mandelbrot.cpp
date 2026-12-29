///////////////////////////////////////////////////////////////////////////////
// Copyright Christopher Kormanyos 2015 - 2026.
// Distributed under the Boost Software License,
// Version 1.0. (See accompanying file LICENSE_1_0.txt
// or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#if defined(__clang__) // NOLINT(cppcoreguidelines-macro-usage)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
#endif

#include <concurrency/stopwatch.h>

#include <mandelbrot/mandelbrot.h>

#if (defined(__cpp_lib_format) && (__cpp_lib_format >= 201907L))
#include <format>
#else
#include <iomanip>
#endif
#include <iostream>
#include <sstream>

auto main() -> int // NOLINT(bugprone-exception-escape)
{
  using namespace ::ckormanyos::mandelbrot; // NOLINT(google-build-using-namespace)

  const config::mandelbrot_config_type
    mandelbrot_config_object
    (
      config::center_x() - config::dx_half(),
      config::center_x() + config::dx_half(),
      config::center_y() - config::dy_half(),
      config::center_y() + config::dy_half(),
      config::max_iter()
    );

  using mandelbrot_generator_type =
    config::my_mandelbrot_generator_type<config::coord_pnt_numeric_type, config::iteration_numeric_type>;

  color::color_stretch_histogram_method local_color_stretches;

  const color::color_functions_bw local_color_functions;

  mandelbrot_generator_type mandelbrot_generator(mandelbrot_config_object);

  using stopwatch_type = concurrency::stopwatch<std::chrono::high_resolution_clock>;

  stopwatch_type my_stopwatch { };

  mandelbrot_generator.generate_mandelbrot_image
  (
    config::filename(),
    local_color_functions,
    local_color_stretches
  );

  const auto execution_time = stopwatch_type::elapsed_time<float>(my_stopwatch);

  {
    #if (defined(__cpp_lib_format) && (__cpp_lib_format >= 201907L))
    const std::string str_time =
      std::format
      (
        "Time for calculation: execution_time: {:.1f}s",
        execution_time
      );
    #else
    std::stringstream strm;

    strm << "Time for calculation: "
         << std::fixed
         << std::setprecision(std::streamsize { INT8_C(1) })
         << "execution_time: "
         << execution_time
         << "s";

    const std::string str_time = strm.str();
    #endif

    std::cout << str_time << std::endl;
  }
}

#if defined(__clang__) // NOLINT(cppcoreguidelines-macro-usage)
#pragma GCC diagnostic pop
#endif
