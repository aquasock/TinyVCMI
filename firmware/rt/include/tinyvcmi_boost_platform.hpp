// SPDX-License-Identifier: GPL-3.0-only
//
// Boost.Config's platform for the AE350: newlib with firmware/rt's POSIX
// threads and clocks.  Boost recognises a platform by its OS macros, which a
// bare-metal riscv-none-elf compiler defines none of, so without this Boost
// sees no platform, no pthreads, and picks Win32 code paths.  This is Boost's
// own generic-unix branch (detail/select_platform_config.hpp): unistd.h, and
// every feature from the POSIX option macros, which the threaded toolchain's
// sysroot sets for what firmware/rt provides.
#ifndef TINYVCMI_BOOST_PLATFORM_HPP
#define TINYVCMI_BOOST_PLATFORM_HPP

#define BOOST_PLATFORM "TinyVCMI AE350 (newlib, cooperative pthreads)"
#ifndef BOOST_HAS_UNISTD_H
#define BOOST_HAS_UNISTD_H
#endif
#include <boost/config/detail/posix_features.hpp>

// Boost takes these from _XOPEN_VERSION, which newlib does not define, but
// they are here: gettimeofday (syscalls.c, for Boost.DateTime's
// microsec_clock), pthread_mutexattr_settype (pthread.c), and newlib's
// log1p and expm1.
#ifndef BOOST_HAS_GETTIMEOFDAY
#define BOOST_HAS_GETTIMEOFDAY
#endif
#ifndef BOOST_HAS_PTHREAD_MUTEXATTR_SETTYPE
#define BOOST_HAS_PTHREAD_MUTEXATTR_SETTYPE
#endif
#ifndef BOOST_HAS_LOG1P
#define BOOST_HAS_LOG1P
#endif
#ifndef BOOST_HAS_EXPM1
#define BOOST_HAS_EXPM1
#endif

#endif
