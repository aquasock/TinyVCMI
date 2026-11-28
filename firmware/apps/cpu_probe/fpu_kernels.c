// SPDX-License-Identifier: GPL-3.0-only
//
// The kernels cpu_probe times twice: built here soft-float, and again in
// fpu_hw.c with the hardware FPU.  KSUFFIX names each build's functions.
#include <math.h>
#include <stdint.h>

#ifndef KSUFFIX
#define KSUFFIX _soft
#endif
#define CAT2(a, b) a##b
#define CAT(a, b) CAT2(a, b)
#define K(name) CAT(name, KSUFFIX)

// a * x + y over an array, the shape of VCMI's scoring loops
double K(k_axpy)(const double *x, double *y, int n, double a)
{
	double s = 0;
	for (int i = 0; i < n; i++) {
		y[i] = a * x[i] + y[i];
		s += y[i];
	}
	return s;
}

// division and comparison, as in ratio and scaling code
double K(k_div)(int n)
{
	double s = 0, d = 1.5;
	for (int i = 1; i <= n; i++) {
		s += (double)i / d;
		if (s > 1e6)
			s -= 1e6;
		d += 0.25;
	}
	return s;
}

// single precision, as in the renderer's scale factors
float K(k_float)(int n)
{
	float s = 0, f = 0.5f;
	for (int i = 0; i < n; i++) {
		s = s * 0.999f + f * (float)(i & 255);
		f = f > 2.0f ? 0.5f : f + 0.01f;
	}
	return s;
}

// integer and double conversion, as in JSON number handling
double K(k_conv)(int n)
{
	double s = 0;
	for (int i = 0; i < n; i++) {
		int v = (int)(s * 0.5) + i;
		s = (double)(v % 1000) * 1.25;
	}
	return s;
}

// square root; built hard, it is fsqrt.d
double K(k_sqrt)(int n)
{
	double s = 0;
	for (int i = 1; i <= n; i++)
		s += __builtin_sqrt((double)i);
	return s;
}
