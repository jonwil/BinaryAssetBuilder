#pragma once

class CFftFloat
{
public:
	CFftFloat( unsigned int order );
	~CFftFloat();
	void DoFft( unsigned int order, int inverse );

	float *real;
	float *imag;
	unsigned int order;
};
