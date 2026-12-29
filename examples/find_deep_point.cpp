///////////////////////////////////////////////////////////////////////////////
// Copyright Salvatore Pennacchio 2026.
// Distributed under the Boost Software License,
// Version 1.0. (See accompanying file LICENSE_1_0.txt
// or copy at http://www.boost.org/LICENSE_1_0.txt)
//

// cd /mnt/c/Users/ckorm/Documents/Ks/PC_Software/NumericalPrograms/mandelbrot
// g++ -std=c++20 -O3 -I. -I/mnt/c/boost/boost_1_90_0 examples/find_deep_point.cpp -o find_deep_point
// ./find_deep_point 180 mandelbrot_cfg_MANDELBROT_XX_DEEP_POINT.h spirals
// level 1: period 101, size 1e-12.4, 54 digits, 0.1 s
// level 2: period 336, size 1e-23.0, 75 digits, 0.2 s
// level 3: period 1068, size 1e-41.9, 113 digits, 0.5 s
// level 4: period 3260, size 1e-75.1, 180 digits, 0.9 s
// level 5: period 9847, size 1e-132.6, 295 digits, 4.4 s
// level 6: period 29585, size 1e-234.4, 498 digits, 10.9 s

#include <mandelbrot/mandelbrot_deep_point_finder.h>

#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <type_traits>

namespace {

struct view_preset
{
  const char* name;
  const char* half_width_power;
  int         half_width_factor;
  unsigned    iterations_per_two_periods;
};

constexpr view_preset view_presets[]
{
  { "spirals",   "0.875", 1, 20U },
  { "tentacles", "0.75", 1,  5U },
  { "halfway",   "0.5",  1,  3U },
  { "minibrot",  "1",    2, 80U }
};

template<typename PointType>
auto write_config_header(std::ofstream& file, const PointType& point, const view_preset& view) -> void
{
  using std::pow;
  using std::sqrt;

  const auto size_abs  = sqrt(point.size.re * point.size.re + point.size.im * point.size.im);
  using size_type      = std::decay_t<decltype(size_abs)>;
  const size_type half = pow(size_abs, size_type(view.half_width_power)) * view.half_width_factor;
  const auto digits    = static_cast<std::streamsize>(point.digits10);
  const std::string dx = half.str(6, std::ios_base::scientific);

  file << "///////////////////////////////////////////////////////////////////////////////\n"
          "//      Copyright Salvatore Pennacchio 2026.\n"
          "// Distributed under the Boost Software License, Version 1.0.\n"
          "//    (See accompanying file LICENSE_1_0.txt or copy at\n"
          "//          http://www.boost.org/LICENSE_1_0.txt)\n"
          "//\n"
          "\n"
          "#ifndef MANDELBROT_CFG_MANDELBROT_XX_DEEP_POINT_H\n"
          "  #define MANDELBROT_CFG_MANDELBROT_XX_DEEP_POINT_H\n"
          "\n"
          "  #if (defined(MANDELBROT_CXX_VERSION) && (MANDELBROT_CXX_VERSION >= 201703L))\n"
          "  namespace ckormanyos::mandelbrot::config {\n"
          "  #else\n"
          "  namespace ckormanyos { namespace mandelbrot { namespace config { // NOLINT(modernize-concat-nested-namespaces)\n"
          "  #endif\n"
          "\n"
          "  // Written by examples/find_deep_point.cpp: the view \"" << view.name
       << "\" centred on the nucleus\n  // of the minibrot of period " << point.period << ".\n"
          "\n"
          "  constexpr char MANDELBROT_FILENAME_STRING[]       = \"MANDELBROT_XX_DEEP_POINT\";\n"
          "\n"
          "  constexpr int  MANDELBROT_COORD_PNT_DIGITS10      = " << point.digits10 << ";\n"
          "  constexpr int  MANDELBROT_ITERATION_DIGITS10      =      28;\n"
          "  constexpr int  MANDELBROT_CALCULATION_PIXELS_X    =     256;\n"
          "  constexpr int  MANDELBROT_CALCULATION_PIXELS_Y    =     256;\n"
          "  constexpr int  MANDELBROT_CALCULATION_ITERATIONS  = " << ((point.period * view.iterations_per_two_periods) / 2U) << ";\n"
          "\n"
          "  constexpr char MANDELBROT_POINT_DX_HALF[]         = \"" << dx << "\";\n"
          "  constexpr char MANDELBROT_POINT_DY_HALF[]         = \"" << dx << "\";\n"
          "  constexpr char MANDELBROT_POINT_CENTER_X[]        = \"" << point.center.re.str(digits) << "\";\n"
          "  constexpr char MANDELBROT_POINT_CENTER_Y[]        = \"" << point.center.im.str(digits) << "\";\n"
          "\n"
          "  template<typename CoordPntNumericType, typename IterateNumericType>\n"
          "  using my_mandelbrot_generator_type = ::ckormanyos::mandelbrot::mandelbrot_generator_perturbative_sa<CoordPntNumericType, IterateNumericType>;\n"
          "\n"
          "  #if (defined(MANDELBROT_CXX_VERSION) && (MANDELBROT_CXX_VERSION >= 201703L))\n"
          "  } // namespace ckormanyos::mandelbrot::config\n"
          "  #else\n"
          "  } // namespace config\n"
          "  } // namespace mandelbrot\n"
          "  } // namespace ckormanyos\n"
          "  #endif\n"
          "\n"
          "#endif // MANDELBROT_CFG_MANDELBROT_XX_DEEP_POINT_H\n";
}

} // namespace

auto main(int argc, char** argv) -> int
{
  using finder_type = ::ckormanyos::mandelbrot::deep_point_finder<3200U>;

  const char*  output { (argc > 2) ? argv[2] : "mandelbrot_cfg_MANDELBROT_XX_DEEP_POINT.h" };

  const std::string requested { (argc > 3) ? argv[3] : "spirals" };

  const bool is_spirals { requested == "spirals" };

  const double target { (argc > 1) ? std::atof(argv[1]) : (is_spirals ? 40.0 : 100.0) };

  const view_preset* view { nullptr };

  for(const auto& preset : view_presets)
  {
    if(requested == preset.name) { view = &preset; }
  }

  if(view == nullptr)
  {
    std::cout << "usage: find_deep_point [digits] [header] [spirals|tentacles|halfway|minibrot]" << std::endl;

    return -1;
  }

  const auto start = std::chrono::steady_clock::now();

  const auto report =
    [&start](const std::size_t level, const finder_type::deep_point& point)
    {
      const double seconds { std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count() };

      std::cout << "level " << level
                << ": period " << point.period
                << ", size 1e" << std::fixed << std::setprecision(1) << point.log10_size
                << ", " << point.digits10 << " digits, " << seconds << " s" << std::endl;
    };

  const auto levels =
    is_spirals ? finder_type::descend_spirals(target, report)
               : finder_type::descend({ finder_type::point_type(0), finder_type::point_type(1) }, target, report);

  if(levels.empty() || (-levels.back().log10_size < target)) { return -1; }

  const auto& last = levels.back();

  std::ofstream file(output);

  write_config_header(file, last, *view);

  return (file.good() ? 0 : -1);
}
