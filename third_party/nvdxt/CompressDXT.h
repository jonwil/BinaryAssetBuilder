#pragma once

#include <dxtlib/dxtlib.h>

// nvDDS::nvDXTcompress with the same result every time, for any number of threads.
NV_ERROR_CODE CompressDXT( nvImage<rgba_t> &image, nvCompressionOptions *options, DXTWriteCallback callback );
NV_ERROR_CODE CompressDXT( const RGBAMipMappedVolumeMap &volume, nvCompressionOptions *options, DXTWriteCallback callback );

// About how much memory the first one takes on top of the image and the result.
unsigned long long GetCompressionMemorySize( const nvImage<rgba_t> &image, const nvCompressionOptions &options );
