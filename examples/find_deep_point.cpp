///////////////////////////////////////////////////////////////////////////////
// Copyright Salvatore Pennacchio 2026.
// Distributed under the Boost Software License,
// Version 1.0. (See accompanying file LICENSE_1_0.txt
// or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#include <mandelbrot/mandelbrot_deep_point_finder.h>

#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>

namespace {

template<typename PointType>
auto write_config_header(std::ofstream& file, const PointType& point) -> void
{
  using std::sqrt;

  const auto size_abs  = sqrt(point.size.re * point.size.re + point.size.im * point.size.im);
  const auto half      = size_abs * 2;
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
          "  // Written by examples/find_deep_point.cpp: the minibrot of period "
       << point.period << ",\n  // centred on its nucleus.\n"
          "\n"
          "  constexpr char MANDELBROT_FILENAME_STRING[]       = \"MANDELBROT_XX_DEEP_POINT\";\n"
          "\n"
          "  constexpr int  MANDELBROT_COORD_PNT_DIGITS10      = " << point.digits10 << ";\n"
          "  constexpr int  MANDELBROT_ITERATION_DIGITS10      =      28;\n"
          "  constexpr int  MANDELBROT_CALCULATION_PIXELS_X    =      64;\n"
          "  constexpr int  MANDELBROT_CALCULATION_PIXELS_Y    =      64;\n"
          "  constexpr int  MANDELBROT_CALCULATION_ITERATIONS  = " << (point.period * 40U) << ";\n"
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

  const double target { (argc > 1) ? std::atof(argv[1]) : 1000.0 };
  const char*  output { (argc > 2) ? argv[2] : "mandelbrot_cfg_MANDELBROT_XX_DEEP_POINT.h" };

  const auto start = std::chrono::steady_clock::now();

  const auto levels =
    finder_type::descend
    (
      { finder_type::point_type(0), finder_type::point_type(1) },
      target,
      [&start](const std::size_t level, const finder_type::deep_point& point)
      {
        const double seconds { std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count() };

        std::cout << "level " << level
                  << ": period " << point.period
                  << ", size 1e" << std::fixed << std::setprecision(1) << point.log10_size
                  << ", " << point.digits10 << " digits, " << seconds << " s" << std::endl;
      }
    );

  if(levels.empty() || (-levels.back().log10_size < target)) { return -1; }

  const auto& last = levels.back();

  std::ofstream file(output);

  write_config_header(file, last);

  return (file.good() ? 0 : -1);
}
