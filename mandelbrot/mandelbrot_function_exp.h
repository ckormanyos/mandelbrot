///////////////////////////////////////////////////////////////////////////////
// Copyright Salvatore Pennacchio 2026.
// Distributed under the Boost Software License,
// Version 1.0. (See accompanying file LICENSE_1_0.txt
// or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef MANDELBROT_MANDELBROT_FUNCTION_EXP_H
  #define MANDELBROT_MANDELBROT_FUNCTION_EXP_H

  #include <complex>

  namespace ckormanyos::mandelbrot {

  // The step and escape callables of the map exp(z) + c, for use with
  // mandelbrot_generator_function.
  //
  // The orbit is taken to escape when the real part of z exceeds 50, where
  // the modulus of exp(z) is above 5e21. This is a rule of the picture, not
  // a proof that the orbit never returns.
  struct mandelbrot_function_exp_step
  {
    auto operator()(std::complex<double>& z, const std::complex<double>& c) const -> bool
    {
      z = std::exp(z) + c;

      return true;
    }
  };

  struct mandelbrot_function_exp_escaped
  {
    auto operator()(const std::complex<double>& z) const -> bool
    {
      return (z.real() > 50.0);
    }
  };

  } // namespace ckormanyos::mandelbrot

#endif // MANDELBROT_MANDELBROT_FUNCTION_EXP_H
