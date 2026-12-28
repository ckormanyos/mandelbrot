///////////////////////////////////////////////////////////////////////////////
// Copyright Salvatore Pennacchio 2026.
// Distributed under the Boost Software License,
// Version 1.0. (See accompanying file LICENSE_1_0.txt
// or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#include <mandelbrot/mandelbrot_deep_point_finder.h>

#include <cmath>
#include <cstddef>
#include <iostream>

auto main() -> int
{
  using finder_type = ::ckormanyos::mandelbrot::deep_point_finder<400U>;

  constexpr std::size_t periods[] { 10U, 27U, 63U, 137U, 314U };
  constexpr double      sizes[]   { -6.649604, -13.704808, -24.432866, -40.299847, -67.140212 };

  const auto levels =
    finder_type::descend
    (
      { finder_type::point_type(0), finder_type::point_type(1) },
      60.0,
      [](const std::size_t level, const finder_type::deep_point& point)
      {
        std::cout << "level " << level << ": period " << point.period << ", log10(size) " << point.log10_size << '\n';
      }
    );

  bool result_is_ok { levels.size() == 5U };

  for(std::size_t i { 0U }; result_is_ok && (i < levels.size()); ++i)
  {
    result_is_ok = (levels[i].period == periods[i]) && (std::fabs(levels[i].log10_size - sizes[i]) < 1.0e-5);
  }

  if(result_is_ok)
  {
    using finder_number = finder_type::point_type;

    const finder_number re("0.00062458493719225640605135048063848489");
    const finder_number im("1.00051140781477639925551303513309078794");

    using std::fabs;

    result_is_ok = (fabs(levels.back().center.re - re) < finder_number("1e-37")) && (fabs(levels.back().center.im - im) < finder_number("1e-37"));
  }

  if(result_is_ok)
  {
    constexpr std::size_t spiral_periods[] { 101U, 336U, 1068U };
    constexpr double      spiral_depths[]  { 12.0, 22.0, 41.0 };

    const auto spirals =
      finder_type::descend_spirals
      (
        40.0,
        [](const std::size_t level, const finder_type::deep_point& point)
        {
          std::cout << "spiral level " << level << ": period " << point.period << ", log10(size) " << point.log10_size << '\n';
        }
      );

    result_is_ok = (spirals.size() == 3U);

    for(std::size_t i { 0U }; result_is_ok && (i < spirals.size()); ++i)
    {
      result_is_ok = (spirals[i].period == spiral_periods[i]) && (-spirals[i].log10_size > spiral_depths[i]) && (-spirals[i].log10_size < spiral_depths[i] + 1.5);
    }
  }

  std::cout << "result_is_ok: " << std::boolalpha << result_is_ok << std::endl;

  return (result_is_ok ? 0 : -1);
}
