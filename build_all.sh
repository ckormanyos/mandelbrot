#!/bin/bash
#
#  Copyright Christopher Kormanyos 2024 - 2026.
#  Distributed under the Boost Software License,
#  Version 1.0. (See accompanying file LICENSE_1_0.txt
#  or copy at http://www.boost.org/LICENSE_1_0.txt)
#

# cd /mnt/c/Users/ckorm/Documents/Ks/PC_Software/NumericalPrograms/mandelbrot

# Build with boost::multiprecision::cpp_dec_float:
# ./build_all.sh --boost=/mnt/c/boost/boost_1_90_0 --my_cc=g++ --stdcc=c++23

# Build with boost::multiprecision::cpp_double_double:
# ./build_all.sh --boost=/mnt/c/boost/boost_1_90_0 --dxtra=MANDELBROT_USE_CPP_DOUBLE_DOUBLE --my_cc=g++ --stdcc=c++23

boost=
dxtra=
ixtra=
my_cc=g++
stdcc=c++20

for arg in "$@"; do
  case ${arg} in
    --boost=*)
      boost="${arg#*=}"
      shift
      ;;
    --dxtra=*)
      dxtra="${arg#*=}"
      shift
      ;;
    --ixtra=*)
      ixtra="${arg#*=}"
      shift
      ;;
    --my_cc=*)
      my_cc="${arg#*=}"
      shift
      ;;
    --stdcc=*)
      stdcc="${arg#*=}"
      shift
      ;;
    *)
      ;;
  esac
done

echo "boost: ${boost}"
echo "dxtra: ${dxtra}"
echo "ixtra: ${ixtra}"
echo "my_cc: ${my_cc}"
echo "stdcc: ${stdcc}"

MY_DEF=
MY_INC=-I$boost

if [[ "${dxtra}" != "" ]]; then
    MY_DEF="-D${dxtra}"
fi

if [[ "${ixtra}" != "" ]]; then
    MY_INC="${MY_INC} -I${ixtra}"
fi

MY_GCC=${my_cc}

MY_STD=${stdcc}

echo 'make the jpeg-6b library'
cd jpeg
make all MY_GCC=${my_cc}
cd ..
echo

echo 'make the libpng-1.6.44.git-2024 library'
cd png/libpng
make all MY_GCC=${my_cc}
cd ../..
echo

echo 'make the libzlib-1.3.1.1-2024 library'
cd png/zlib
make all MY_GCC=${my_cc}
cd ../..
echo

echo 'verify existence of libs'
ls -la ./png/libpng/libpng-1.6.44.git-2024/obj/libpng16.a ./png/zlib/zlib-1.3.1.1-2024/obj/libz.a ./jpeg/jpeg-6b-2022/obj/libjpeg-6b.a
res_makelibs=$?
echo

echo 'compiler version'
echo
${MY_GCC} -v
echo

echo 'compile test/test_mandelbrot.cpp to test_mandelbrot.o'
${MY_GCC} -x c++ -c -finline-functions -march=native -mtune=native -O3 -Wall -Wextra -Wmissing-include-dirs -std=${MY_STD} ${MY_DEF} -I. -Ipng/zlib/zlib-1.3.1.1-2024 -Ipng/libpng/libpng-1.6.44.git-2024 -Ijpeg/jpeg-6b-2022 ${MY_INC} -pthread test/test_mandelbrot.cpp -o test_mandelbrot.o
echo

echo 'link test_mandelbrot.o with libraries to create test_mandelbrot.exe'
${MY_GCC} -x none -march=native -mtune=native test_mandelbrot.o ./png/libpng/libpng-1.6.44.git-2024/obj/libpng16.a ./png/zlib/zlib-1.3.1.1-2024/obj/libz.a ./jpeg/jpeg-6b-2022/obj/libjpeg-6b.a -lpthread -o test_mandelbrot.exe
echo

echo 'verify existence of test_mandelbrot.exe'
ls -la ./test_mandelbrot.exe
res_maketest=$?
echo

FINDER_STD=${MY_STD}
if [[ "${FINDER_STD}" == "c++14" || "${FINDER_STD}" == "c++17" ]]; then
    FINDER_STD="c++20"
fi

echo 'compile and link test/test_deep_point_finder.cpp to test_deep_point_finder.exe'
${MY_GCC} -x c++ -march=native -mtune=native -O3 -Wall -Wextra -std=${FINDER_STD} ${MY_DEF} -I. ${MY_INC} test/test_deep_point_finder.cpp -o test_deep_point_finder.exe
ls -la ./test_deep_point_finder.exe
res_makefinder=$?
echo

echo 'compile and link test/test_mandelbrot_function.cpp to test_mandelbrot_function.exe'
${MY_GCC} -x c++ -march=native -mtune=native -O3 -Wall -Wextra -std=${MY_STD} ${MY_DEF} -I. -Ipng/zlib/zlib-1.3.1.1-2024 -Ipng/libpng/libpng-1.6.44.git-2024 -Ijpeg/jpeg-6b-2022 ${MY_INC} -pthread test/test_mandelbrot_function.cpp -o test_mandelbrot_function.exe
ls -la ./test_mandelbrot_function.exe
res_makefunction=$?
echo

result_total=$((res_makelibs+res_maketest+res_makefinder+res_makefunction))


echo "res_makelibs : "  "${res_makelibs}"
echo "res_maketest : "  "${res_maketest}"
echo "res_makefinder : "  "${res_makefinder}"
echo "res_makefunction : "  "${res_makefunction}"
echo "result_total : "  "${result_total}"
echo

exit ${result_total}
