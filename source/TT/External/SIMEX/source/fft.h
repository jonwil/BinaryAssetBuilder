#pragma once

namespace SIMEX
{

int FFT_InitComplex( void **fft, int order );
int FFT_InitReal( void **fft, int order );
int FFT_Free( void **fft );
void FFT_ForwardComplex( void *fft, float *buffer );
void FFT_ForwardReal( void *fft, float *buffer );

}
